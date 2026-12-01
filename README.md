# muduo-lite

基于 C++11 和 Linux 系统接口实现的 Reactor 网络库，并在其上实现了一个简易 HTTP 服务器。

这是我的网络编程学习项目。参考 muduo 的设计思路，结合课程从 Socket、epoll 封装开始实现，逐步补上事件循环、连接管理、时间轮和 HTTP 处理。项目目前以理解执行流程、处理边界条件为主，不是 muduo 的兼容实现，也不用于生产环境。

## 实现内容

- **主从 Reactor**：主 EventLoop 接收连接，将连接交给工作线程中的 EventLoop 处理。
- **事件分发**：用 Channel 管理描述符及回调，Poller 封装 epoll，EventLoop 负责就绪事件和任务队列。
- **跨线程任务投递**：通过任务队列和 eventfd 唤醒目标线程；区分立即执行、排队执行与定时执行。
- **连接管理**：维护输入/输出缓冲区、连接状态及建立、消息、关闭回调；数据未发送完时监听可写事件继续发送。
- **时间轮**：使用 timerfd 驱动秒级时间轮，支持定时任务、活动刷新及非活跃连接释放。
- **HTTP**：解析请求行、请求头和基于 Content-Length 的正文；提供正则路由、查询参数解析、静态文件及响应构造。

核心实现集中在 `source/Server.hpp`，HTTP 层位于 `source/http/http.hpp`。

## 结构与执行流程

```text
                         主 EventLoop
                              │
                        Acceptor 接收连接
                              │
                        LoopThreadPool
                      ┌───────┼───────┐
                      ▼       ▼       ▼
                 EventLoop EventLoop EventLoop
                      │
                 Connection
                  ├── Channel → Poller / epoll
                  ├── 输入、输出 Buffer
                  ├── 连接状态与业务回调
                  └── 非活跃连接定时任务
                      │
                  HttpServer
                  ├── HttpContext：请求解析状态
                  ├── HttpRequest / HttpResponse
                  └── 路由回调 / 静态文件处理
```

EventLoop 的一轮处理分为三步：等待就绪事件、分发事件回调、执行队列任务。

`RunInLoop()` 在所属线程中可以立即执行，跨线程时转为排队；`QueueInLoop()` 将操作排队到目标 loop；`RunAfter()` 则通过时间轮延迟执行。排队不是设置延时时间，这两类接口承担不同职责。

连接超时时调用 `Release()`，将实际释放操作排到事件处理之后，避免在遍历本轮就绪 Channel 时直接销毁后续仍可能使用的连接。

## 构建与运行

### 环境

- Linux：依赖 epoll、eventfd、timerfd 等接口
- 支持 C++11 的 g++
- Make、POSIX Threads
- curl：用于验证 HTTP 接口

### HTTP 示例

在仓库根目录执行：

```bash
cd source/http
make -B
./Main
```

使用 `make -B` 是因为当前 Makefile 没有完整跟踪头文件依赖，修改 `.hpp` 后需要确保重新编译。

示例监听 `8080`，配置 3 个工作线程，HTTPServer 默认非活跃超时为 10 秒。静态目录为相对路径 `./wwwroot/`，请从 `source/http` 目录启动程序。

另开终端：

```bash
# 静态测试页
curl --noproxy '*' -v http://127.0.0.1:8080/

# GET：回显解析后的请求信息
curl --noproxy '*' -v 'http://127.0.0.1:8080/hello?name=lcx'

# POST：回显请求正文
curl --noproxy '*' -v \
  -H 'Content-Type: text/plain' \
  --data 'hello from client' \
  http://127.0.0.1:8080/login
```

当前 `Main.cc` 注册了这些示例路由：

| 方法   | 路径        | 行为                                   |
| ------ | ----------- | -------------------------------------- |
| GET    | `/hello`    | 回显请求信息                           |
| POST   | `/login`    | 回显请求信息，不包含实际登录或鉴权逻辑 |
| PUT    | `/1234.txt` | 回显请求信息，不执行实际文件上传       |
| DELETE | `/1234.txt` | 回显请求信息，不执行实际文件删除       |

`/` 用于访问 `wwwroot/index.html`。

### 添加路由

下面的接口与现有 HTTP 示例一致：

```cpp
#include "http.hpp"

void Ping(const HttpRequest& req, HttpResponse* resp)
{
    resp->SetContent("pong\n", "text/plain");
}

int main()
{
    HttpServer server(8080, 10);
    server.SetThreadConut(3);
    server.Get("/ping", Ping);
    server.Listen();
}
```

`SetThreadConut` 是当前代码中的接口名称。业务回调运行在连接所属的 EventLoop 线程，长时间阻塞会拖延该线程中的其他连接及定时任务。

## 测试

`test/` 下保留了开发过程中使用的场景客户端：

- `client1.cc`：连接复用与连接关闭相关测试。
- `client2.cc`：请求后间隔等待，观察非活跃连接超时释放。
- `client3.cc`：声明的 Content-Length 大于实际正文，检查不完整请求的处理。
- `client4.cc`：多个客户端并发连接，配合服务端耗时回调观察事件处理和超时释放。
- `client5.cc`：一次发送多个 HTTP 请求，观察请求边界与连续解析。
- `client6.cc`：大文件上传测试的预留说明，尚未实现完整测试。

这些客户端是手工场景测试，不是完整的自动化测试集；部分程序会循环运行，部分以 `assert` 表达预期，需要结合服务端日志判断结果。一次 `Recv()` 也不保证读到完整 HTTP 响应。

例如，从仓库根目录编译一个客户端：

```bash
g++ -std=c++11 -g test/client2.cc -pthread -o /tmp/muduo-client2
/tmp/muduo-client2
```

测试耗时业务时，需要在服务端回调中人为加入延迟；客户端的 `sleep()` 只会暂停客户端，不会模拟服务端业务阻塞。正常运行和压测前应移除这类人为延迟。

### 一次本机压测记录

使用 WebBench 1.5，客户端与服务端运行在同一台主机，通过 loopback 请求 `/hello`：

```bash
./webbench -c 2000 -t 60 http://127.0.0.1:8080/hello
```

工具输出：

```text
Runing info: 2000 clients, running 60 sec.

Speed=125353 pages/min, 272722 bytes/sec.
Requests: 125353 susceed, 0 failed.
```

该轮平均约 **2089 次请求/秒**，WebBench 报告失败数为 0。请求使用 HTTP/1.0；这个结果不代表长连接吞吐量，也不是服务器性能上限。

测试端与服务端共享 CPU、内存和调度资源，同时省去了外部网络开销。硬件配置及完整资源采样未随该次结果归档，因此这里保留为阶段性记录，不用于跨机器性能比较。WebBench 的成功计数也不能替代状态码、响应正文、内存使用和连接回收的完整检查。

WebBench 需单独准备，不是项目构建依赖。

## 调试中重点处理的问题

这个项目里，比搭起类结构更花时间的是确认边界条件和对象生命周期。

- **原始行长度与解析文本长度**：请求头去掉 CRLF 后，字符串长度会变；Buffer 必须按原始字节数消费，否则后续请求边界会错位。
- **不完整正文**：Content-Length 是总长度，不是本次已收到的数据量。每次消费不能超过当前 Buffer 中的可读字节，并保留解析状态等待后续数据。
- **EOF 与暂时无数据**：`recv()` 返回 0 表示对端关闭发送方向；非阻塞场景暂时无数据通过错误返回与 `EAGAIN` 区分，不能在封装时混成同一种结果。
- **时间轮任务所有权**：轮中保存 shared_ptr，按 ID 查找的表保存 weak_ptr。任务到期开始析构后，weak_ptr 的 `lock()` 可能失败，不能直接解引用。
- **释放时机**：从 epoll 中删除描述符，不会自动清除已经收集到本轮就绪列表里的 Channel 指针。超时关闭应避免在事件遍历中直接销毁其他待处理连接。
- **timerfd 的读取结果**：`read()` 的返回值是字节数，缓冲区里的整数才是累计到期次数；事件循环被长任务阻塞后，需要按实际到期次数推进时间轮。

调试主要使用 GDB、ASan/UBSan、curl 和连接建立/关闭日志。场景测试通过只说明覆盖到的路径符合预期，不等于所有并发和异常分支都已验证。

## 当前边界

- 这是学习实现，参考了课程代码及 muduo 思路，不是独立从零设计的生产级网络库。
- HTTP 层实现了常用演示路径，不承诺完整符合 HTTP/1.1；TLS、chunked 编码、完整协议健壮性与安全审计不在当前实现范围内。
- 请求正文和静态文件采用内存缓冲方式，大文件上传、流式落盘及内存上限控制仍需完善；大文件测试尚未完成。
- 耗时业务直接运行在 I/O 线程，目前没有独立的业务任务线程池来隔离阻塞操作。
- `source/echo/` 和 `example/` 保留了较早阶段的示例，接口可能落后于当前核心实现；当前以 HTTP 示例为主要运行入口。
- 构建依赖管理、自动化回归测试和模块拆分仍比较简单，后续优先补充这些工程化内容。

测试服务建议通过本机或 SSH 隧道访问，不要将这个尚未加固的 HTTP 服务器长期直接暴露到公网。

## 目录

```text
source/
├── Server.hpp            # Socket、Buffer、Reactor、连接、线程与时间轮
├── http/
│   ├── http.hpp          # HTTP 解析、路由和响应处理
│   ├── Main.cc           # HTTP 示例入口
│   ├── Makefile
│   └── wwwroot/          # 静态测试页面
└── echo/                 # 早期 TCP 回显示例
example/                  # 各模块的学习实验
 test/                    # 场景测试客户端
```

## 参考

- [muduo](https://github.com/chenshuo/muduo)：Reactor 网络库的设计参考。
- Linux 系统与网络编程课程及配套代码：基础封装、时间轮与 HTTP 实现的学习参考。
- Linux man-pages：`epoll(7)`、`eventfd(2)`、`timerfd_create(2)`、`recv(2)`。
