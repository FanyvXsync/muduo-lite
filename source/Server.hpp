#pragma once

#include <iostream>
#include <cassert>
#include <vector>
#include <string>
#include <cstdint>
#include <cstring>
#include <ctime>
#include <unistd.h>
#include <mutex>
#include <thread>
#include <sys/eventfd.h>
#include <sys/timerfd.h>
#include <memory>
#include <condition_variable>

#include <netinet/in.h> // 结构体
#include <arpa/inet.h> // 字节序
#include <sys/socket.h> // 套接字
#include <fcntl.h>

#include <sys/epoll.h>
#include <functional>
#include <unordered_map>

#include <typeinfo>

#include <signal.h>

#define INF 0
#define DBG 1
#define ERR 2
#define LOG_LEVEL DBG

#define LOG(level,format, ...) \
do\
{\
    if(level < LOG_LEVEL) break;\
    time_t t = time(NULL);\
    struct tm* ltm = localtime(&t);\
    char tmp[32] = {0};\
    strftime(tmp, 32, "%H:%M:%S", ltm);\
    fprintf(stdout, "[%s %s:%d]" format "\n", tmp, __FILE__, __LINE__, ##__VA_ARGS__);\
}while(0)

#define INF_LOG(format, ...) LOG(INF, format, ##__VA_ARGS__)
#define DBG_LOG(format, ...) LOG(DBG, format, ##__VA_ARGS__)
#define ERR_LOG(format, ...) LOG(ERR, format, ##__VA_ARGS__)



#define BUFFER_DEFAULT_SIZE 1024


class Buffer
{
private:
    char* Begin()
    {
        return &*_buffer.begin();
    }

public:
    //构造 很重要
    Buffer():_readIdx(0), _writeIdx(0),_buffer(BUFFER_DEFAULT_SIZE)
    {}

    // 获取写入起始地址
    char* WritePosition()
    {
        // 空间起始地址 + 写偏移量
        // 起始元素迭代器  解引用后取地址, 就拿到了空间起始地址
        return Begin() + _writeIdx;
    }
    // 获取读取起始地址
    char* ReadPosition()
    {
        return Begin() + _readIdx;
    }
    // 获取空闲空间大小  前沿(缓冲区末尾)和后沿
    uint64_t TailIdleSize()
    {
        // 总大小 减去写偏移位置
        return _buffer.size() - _writeIdx;
    }
    uint64_t HeadIdleSize()
    {
        return _readIdx;  
    }
    // 获取可读数据大小
    uint64_t ReadAbleSize()
    {
        // 写偏移 - 读偏移
        return _writeIdx - _readIdx;
    }
    // 读偏移向后移动
    void MoveReadOffset(uint64_t len)
    {
        // 但是要注意, len 超过 可读空间大小怎么办?
        assert(len <= ReadAbleSize());
        _readIdx += len;
    }
    // 写偏移向后移动
    void MoveWriteOffset(uint64_t len)
    {
        // 数据总是向后添加的 所以 writeIdx 其实不怎么关心前面
        assert(len <= TailIdleSize());
        _writeIdx += len;
        // 没有挪动数据 没有往回缩
    }
    // 确保可写空间足够  不够了考虑是挪还是扩容
    // (扩容这个东西 有数据拷贝的 本身效率就不高)
    void EnsureWriteSpace(uint64_t len)
    {
        // 三个情况
        if(TailIdleSize() >= len) return ;
        
        // 末尾空间空间不够, 则判断加上起始位置的空闲空间大小是否足够, 够了就移动数据到开始
        if(len <= TailIdleSize() + HeadIdleSize())
        {
            //可读数据 移动到 起始位置
            uint64_t readSzie = ReadAbleSize();
            // std::copy
            std::copy(ReadPosition(), ReadPosition() + readSzie, Begin());
            _readIdx = 0;  // 读偏移归零
            _writeIdx = readSzie; 
        }
        else
        {
            // 总体空间都不够  不移动数据, 直接扩容即可
            // 在 写偏移之后 扩容足够空间
            _buffer.resize(_writeIdx + len);
        }

    
    }


    // 写入数据 
    void Write(const void* data, uint64_t len)
    {
        // 两点 足够空间, 拷贝数据进去
        EnsureWriteSpace(len);
        const char* d = (const char * ) data;
        std::copy(d, d + len, WritePosition()); // 函数模板参数不统一了
        // 移动?

    }
    // 读取数据
    void Read(void* buffer, uint64_t len)
    {
        // 要求 获取的数据大小 必须小于 可读数据大小
        // void* 没有步长的
        assert(len <= ReadAbleSize());
        std::copy(ReadPosition(), ReadPosition() + len, (char*)buffer);        
    
        //
    }
    // 清空缓冲区
    void Clear()
    {
        _writeIdx = 0;
        _readIdx = 0;
    }

    void WriteAndPush(const void* data, uint64_t len)
    {
        if (len == 0) return;
        Write(data, len);
        MoveWriteOffset(len);
    }

    void WriteString(const std::string& data)
    {
        Write(data.c_str(), data.size());
    }

    void WriteBuffer(Buffer& data)
    {
        Write(data.ReadPosition(), data.ReadAbleSize());
    }

    void WriteStringAndPush(const std::string& data)
    {
        WriteString(data);
        MoveWriteOffset(data.size());
    }

    void WriteBufferAndPush(Buffer& data)
    {
        WriteBuffer(data);
        MoveWriteOffset(data.ReadAbleSize());
    }

    std::string ReadAsString(uint64_t len)
    {
        assert(len <= ReadAbleSize());
        std::string str;
        str.resize(len);

        Read(&str[0], len); // 绕开 const char*
        return str;
    }
    // 读取了 并且把读取的数据 弹出
    void ReadAndPop(void* buf, uint64_t len)
    {
        Read(buf, len);
        MoveReadOffset(len);
    }

    std::string ReadAsStringAndPop(uint64_t len)
    {
        std::string str = ReadAsString(len);
        MoveReadOffset(len);
        return str;
    }
    // write 系列

    // HTTP 特殊的 提取一行数据
    char* FindCRLF()
    {
        // 一个个找把  find   memmem  memchr
        char* res = (char*)memchr(ReadPosition(), '\n', ReadAbleSize());
        return res;
    }

    // 获取一行数据 针对 Ascll 码字符
    std:: string GetLine()
    {
        char* pos = FindCRLF();
        if(pos == nullptr) return "";
        
        return ReadAsString(pos - ReadPosition() + 1); // 把换行字符也取出来    
    }

    std::string GetLineAndPop()
    {
        std::string str = GetLine();
        MoveReadOffset(str.size());

        return str;
    }


private:
    std::vector<char> _buffer;// vector 空间管理
    uint64_t _readIdx; // 读偏移
    uint64_t _writeIdx; // 写偏移
};


#define MAX_LISTEN 1024

class Socket
{
public:
    Socket():_sockfd(-1) {}
    Socket(int sockfd):_sockfd(sockfd){}
    ~Socket(){ Close(); }

    //创建套接字
    bool Create()
    {
        // int socket(int domain, int type, int protoal
        _sockfd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if(_sockfd < 0)
        {
            ERR_LOG("CREATE SOCKET FAILED");
            return false;
        }
        return true;
    }
    //绑定地址信息
    bool Bind(const std::string& ip, uint16_t port)
    {
        struct sockaddr_in addr;
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);

        addr.sin_addr.s_addr = inet_addr(ip.c_str());
        socklen_t len = sizeof(addr);

        // int bind (int sockfd, struct sockaddr* addr, socklen_t len)
        int ret = bind(_sockfd, (struct sockaddr*) &addr, len);
        if(ret < 0)
        {
            ERR_LOG("BIND SOCKET FAILED");
            return false;
        }
        return true;
    }


    //开始监听
    bool Listen(int backlog = MAX_LISTEN)
    {
        //不限制总数 限制某一时间的并发链接数
        int ret = listen(_sockfd, backlog);
        if(ret < 0)
        {
            ERR_LOG("Listen SOCKET FAILED");
            return false;
        }
        return true;
    }

    //向服务器发起连接
    bool Connect(const std::string& ip, uint16_t port)
    {
        // int connect(int sockfd, struct sockaddr* addr, socklen_t len)
        struct sockaddr_in addr;
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);

        addr.sin_addr.s_addr = inet_addr(ip.c_str());
        socklen_t len = sizeof(addr);

        // int bind (int sockfd, struct sockaddr* addr, socklen_t len)
        int ret = connect(_sockfd, (struct sockaddr*) &addr, len);
        if(ret < 0)
        {
            ERR_LOG("CONNECR SERVER FAILED");
            return false;
        }
        return true;
    
    
    }

    //获取新连接
    int Accept()
    {
        int newfd = accept(_sockfd, NULL, NULL);
        if(newfd < 0)
        {
            ERR_LOG("ACCEPT FAILED");
            return false;
        }

        return newfd;
    }

    //接收数据
    ssize_t Recv(void* buf, size_t len, int flag = 0)
    {
        // ssize recv (_sockfd, buf, size_t len, int flag);
        ssize_t ret = recv(_sockfd, buf, len, flag);
        if(ret < 0)
        {
            if(errno == EAGAIN || errno == EINTR)
            {
                return 0;
            }
            ERR_LOG("SOCKET RECV FAILED: %s", strerror(errno));
            return -1;
        }

        return ret;
    }

    //发送数据
    ssize_t Send(const void* buf, size_t len, int flag = 0)
    {
        // Send ()
        ssize_t ret = send(_sockfd, buf, len, flag);
        if(ret < 0)
        {
            if(errno == EAGAIN || errno == EINTR)
            {
                return 0;
            }
            ERR_LOG("SOCKET SEND FAILED");
            return -1;
        }

        return ret; //实际发送的数据长度 外界根据这个长度来决定如何处理
    }

    ssize_t NonBlockRecv(void* buf, size_t len)
    {
        return Recv(buf, len, MSG_DONTWAIT);
    }
    ssize_t NonBlockSend(void* buf, size_t len)
    {
        if(len == 0) return 0;
        return Send(buf, len, MSG_DONTWAIT);
    }
    

    //关闭套接字
    void Close()
    {
        if(_sockfd != -1)
        {
            close(_sockfd);
            _sockfd = -1;
        }
    }
    //创建一个服务端连接
    bool CreateServer(uint16_t port, const std::string& ip = "0.0.0.0", bool flag = false)
    {
        //1. 创建套接字， 2.绑定地址， 3.开始监听 4.设置非阻塞， 5.启动地址重用
        if(!Create()) return false;
        if(flag)NonBlock();

        ReuserAddress();

        if(!Bind(ip, port)) return false;   
    
        if(!Listen()) return false;

        
        
        return true;
    }
    //创建一个客户端连接
    bool CreateClient(uint16_t port, const std::string& ip)
    {
        //1.创建套接字, 2.链接服务器  不用手动绑定端口
        //
        if(!Create()) return false;
        if(!Connect(ip, port)) return false;

        return true;
    }
    //设置套接字选项开启地址端口重用
    void ReuserAddress()
    {
        //setsockopt  设置套接字选项
        // int fd, int level, int optname, void* val, int vallen
        int val = 1;
        setsockopt(_sockfd, SOL_SOCKET, SO_REUSEADDR, (void*)&val, sizeof val);
        val = 1;
        setsockopt(_sockfd, SOL_SOCKET, SO_REUSEPORT, (void*)&val, sizeof val);
    
    }
    //设置套接字阻塞属性设置为非阻塞
    void NonBlock()
    {
        int flag = fcntl(_sockfd, F_GETFL, 0);
        fcntl(_sockfd, F_SETFL, flag | O_NONBLOCK);
    }

    int Fd() {return _sockfd; }

private:
    int _sockfd;
};


class Poller;
class EventLoop;


class Channel
{
using EventCallBack = std::function<void()>;
public:
    Channel(EventLoop *loop , int fd): _fd(fd), _loop(loop)
    ,_events(0), _revents(0)
    {} // 会有少量修改  因为最后要放到 eventloop 里面去关联

    int Fd() { return _fd ;}

    bool ReadAble()
    {
        return (_events & EPOLLIN); // 看看 读事件监控当年有没有监控读事件
    }

    bool WriteAble()
    {
        return (_events & EPOLLOUT);
    }

    void EnableRead()
    {
        _events |= EPOLLIN;
        // 注意 这里还没放到 epoll 里面, 还是用户态
        // 后面添加 因为 别的接口还没写 eventloop
        Update();
    }

    void EnableWrite()
    {
        _events |= EPOLLOUT;
        Update();
    }

    void DisableRead() 
    {
        _events &= ~EPOLLIN;
        Update();
    }

    void DisableWrite()
    {
        _events &= ~EPOLLOUT;
        Update();
    }

    void DisableAll()
    {
        _events = 0; // 直接设置 0 就可以了
        Update();
    }

    void Remove(); // 移除监控  之前说关闭是 fd 还是在 epoll 的红黑树里面, 还是可以随时可以启动的   // 这里是 要直接把节点从红黑树里面拿出来的  // 调 eventloop 里面的接口
   
    
    uint32_t GetEvent() 
    {
        return _events;
    }

    void SetReadCallBack(const EventCallBack& cb) { _read_callback = cb; }
    void SetWriteCallBack(const EventCallBack& cb) { _write_callback = cb; }
    void SetErrorCallBack(const EventCallBack& cb) { _error_callback = cb; }
    void SetCloseCallBack(const EventCallBack& cb) { _close_callback = cb; }
    void SetEventCallBack(const EventCallBack& cb) { _event_callback = cb; }
    

    void HandleEvent() // 事件处理 一旦触发了事件 调用这个, 根据不同的事件来调用不同的事件
    // 自己触发了什么事件 怎么处理 自己决定 eventloop 不管
    {
        if((_revents & EPOLLIN) || (_revents & EPOLLRDHUP) || (_revents & EPOLLPRI))
        {
            if(_read_callback) _read_callback();
            if(_event_callback) _event_callback();  // 任意事件的处理 是针对读和写来说的  而且放到事件处理之后 刷新活跃度
                                                    // 错误处理我们会直接释放链接
        }
        if(_revents & EPOLLOUT)
        {
            if(_write_callback) _write_callback();
            if(_event_callback) _event_callback();
        }
        // 有可能释放链接的操作 一次只处理一个  安全第一
        if(_revents & EPOLLERR)
        {
            if( _error_callback) _error_callback();
        }
        else if(_revents & EPOLLHUP)
        {
            if(_close_callback) _close_callback();
        }

        // 一旦出错 会释放链接 没有必要再调用任意事件回调  放到关闭释放的前面来调用

    }

    void SetREvents(uint32_t events) 
    {
        _revents = events;
    }  // 设置监控了哪些事件

    void Update();
   

private:
    uint32_t _events; // 当前要监控的事件
    uint32_t _revents; // 监控成功的事件

    // 注意 这个 类 是 要和别的模块结合的
    // 有些成员还定不了  是 Connection 的子模块

    EventCallBack _read_callback;
    EventCallBack _write_callback;
    EventCallBack _error_callback;
    EventCallBack _close_callback;
    EventCallBack _event_callback;

    int _fd;
    EventLoop *_loop;

    // 参数是 Connection 相关的信息, 因为要把 Connection 放到 eventloop 里面
};

#define MAX_EPOLLEVENTS 1024

class Poller
{
private:
    // 对 Epoll 的操作
    void Update(Channel* channel, int op)
    {
        // int epoll_ctl(int _epollfd, int op, int fd,struct epoll_event* op);
        int fd = channel->Fd();

        struct epoll_event ev;
        ev.data.fd = fd;
        //...//
        ev.events = channel->GetEvent();
        int ret = epoll_ctl(_epfd, op, fd, &ev);
        if(ret < 0)
        {
            const int err = errno;
            ERR_LOG("EPOLL_CTL_FAILED: epfd=%d op=%d fd=%d errno=%d %s",
            _epfd, op, fd, err, strerror(err));

            return;
        }    
    
    }
    // 判断是否已经添加事件监控
    bool HasChannel(Channel* channel)
    {
        // 找 hash 表
        auto it = _channels.find(channel->Fd());
        if(it == _channels.end()) 
        {
            return false;
        }

        return true;
    }

public:
    Poller()
    {
        //EPOLL 创建
        _epfd = epoll_create(MAX_EPOLLEVENTS);
    }

    void UpdateEvent(Channel* channel)
    {
        // 先判断是否存在  不存在添加 存在就更新
        if(HasChannel(channel))
        {
           
            Update(channel, EPOLL_CTL_MOD);
        }
        // 添加  EPOLL_CTL_ADD
        else
        {
            Update(channel, EPOLL_CTL_ADD);
            _channels.insert(std::make_pair(channel->Fd(), channel));
        }
        // EPOLL_CTL_MOD
    }
    void RemoveEvent(Channel* channel)
    {
        // 移除 EPOLL
        if(!HasChannel(channel)) return;


        Update(channel, EPOLL_CTL_DEL);
        
        // 移除 hash
        auto it = _channels.find(channel->Fd());
        if(it != _channels.end())
        {
            _channels.erase(it);
        }
    }
    
    //开始监控  返回活跃链接
    void Poll(std::vector<Channel*> *active)
    {
        // int epoll_wait(int epfd, struct epoll_event* evs, int maxevents, int timeout);
        int nfds = epoll_wait(_epfd, _evs, MAX_EPOLLEVENTS, -1);
        // active  设置实际就绪事件
        if(nfds < 0)
        {
            if(errno == EINTR) return;
            ERR_LOG("EPOLL_WAIT FAILED");
        }
        for(int i = 0; i < nfds; i++)
        {
            auto it = _channels.find(_evs[i].data.fd);
            assert(it != _channels.end());

            it->second->SetREvents(_evs[i].events);
            active->push_back(it->second);
        }

    }


private:
    int _epfd;
    struct epoll_event _evs[MAX_EPOLLEVENTS];
    std::unordered_map<int, Channel*> _channels;
};



using TaskFunc = std::function<void()>;
using ReleaseFunc = std::function<void()>;

class TimerTask  //定时器任务
{

public:
    TimerTask(uint64_t id, uint32_t delay, const TaskFunc& cb)  // 这个 id 保持唯一性 不能自己生成, 多线程生成重复的 需要外界给
    :_id(id), _timeout(delay), _task_cb(cb), _iscannel(false)
    {
    }
    
    void SetRelease(const ReleaseFunc &rf)  // 释放要怎执行 他也不知道传一个进来
    {
        _release = rf;
    }

    void Cannel()
    {
        _iscannel = true;
    }
    
    ~TimerTask()
    {
        if(!_iscannel) _task_cb();  
        _release(); 
    }

    uint32_t DelayTime()
    {
        return _timeout;
    }

private:
    uint64_t _id;//首先要能找的着   任务可能很多
    uint32_t _timeout;//应该什么时候被执行  刷新的时候延迟固定的事件就可以了
    bool _iscannel;

    TaskFunc _task_cb;
    ReleaseFunc _release;
};



class TimerWheel
{
    using WeakTask = std::weak_ptr<TimerTask>;    // 二次添加同一个定时器对象 找到他们共同的计数器 ?
    using PtrTask = std::shared_ptr<TimerTask>;   // 时间轮里面的对象是智能指针

private:
    // 添加定时任务  添加进来的是一个可调用对象, 但是我们要进行封装成一个 timertask 对象
    void TimerAddInLoop(uint64_t id, uint32_t delay, const TaskFunc &cb)
    {
        PtrTask pt(new TimerTask(id, delay, cb));// 新建智能指针对象
        //std::cout << "----\n"; 
        pt->SetRelease(std::bind(&TimerWheel::RemoveTimer, this, id));// 设置 Release , 用到 bind  this 指针 和 id
        //std::cout << "----\n"; 
        // 设置 hash 表, 注意 这里面不能放 shared_ptr, 如果放了, 引用计数 永远不会为 0 了
        _timer[id] = WeakTask(pt);
        //std::cout << "----\n"; 
        // 这里也要 添加 _wheel  tick + delay 的位置
        _wheel[(_tick + delay) % _capacity].push_back(pt);
    
        // 添加定时任务 在任何一个线程都有可能  但是 定时器和 EventLoop绑定, 所以 必须在Eventloop 里面执行 是绑定的
        // 所以
    }


    // 定时任务刷新
    void TimerRefreshInLoop(uint64_t id)
    {
        auto it = _timer.find(id); // 先找找这个定时任务有没有 找着了再刷新
        if(it == _timer.end()) 
        {
            std::cerr << "fresh not find" << std::endl;
            return;
        }
        // 通过保存的定时器对象的 weakptr  , 构造出一个 shared_ptr  添加到 轮子里面
        // 如何? 成员函数  lock  , 获取 wptr 的 sptr
        PtrTask pt = it->second.lock();
        int delay = pt->DelayTime();
        _wheel[(_tick + delay) % _capacity].push_back(pt);
        // 重新添加到轮子里面 放到哪里呢? 超时时间 接口获取
        // 添加到 tick + delay 的位置  但是注意是环形的
    }


    // 取消定时任务
    // 不能从 时间轮里面考虑 因为管理对象也要被销毁 相当于是提前执行任务了
    // 从任务本身出发  iscannel, 析构里面就不执行了
    void TimerCannelInLoop(uint64_t id)
    {
        // 先找到
        auto it = _timer.find(id); 
        if(it == _timer.end()) 
        {
            std::cerr << "cannel not find" << std::endl;
            return;
        }
        // shared_ptr 管理的对象存在 就可以取消了
        PtrTask pt = it->second.lock();
        pt->Cannel();
    }


public:
    
    // 构造
    TimerWheel(EventLoop *loop) :_capacity(60)
    , _tick(0)
    , _wheel(_capacity)
    ,_timerFd(CreateTimerFd())
    ,_loop(loop)
    ,_timerChannel(new Channel(loop, _timerFd))
    {
        SetTimerFd();
        
        // 设置回调
        _timerChannel->SetReadCallBack(std::bind(&TimerWheel::OnTime, this));
        _timerChannel->EnableRead();
    }



    // 创建 TimeFd
    int  CreateTimerFd()
    {
        int  rfd = timerfd_create(CLOCK_MONOTONIC, 0);
        if(rfd < 0)
        {
            ERR_LOG("CREATE TIMERFD FAILED");
            abort();
        }

        // 初始化
        return rfd;
    }

    void SetTimerFd()
    {
        struct itimerspec itim;
        struct timespec tim;
        tim.tv_sec = (time_t) 1;
        tim.tv_nsec = 0;

        itim.it_interval = tim;
        itim.it_value = tim;
        
 
        int ret = timerfd_settime(_timerFd, 0, &itim, nullptr);
        if(ret < 0)
        {
            ERR_LOG("SET TIMERFD FAILED");
            abort();
        }   
    }

    // void OnTime()  读取  然后执行任务  这是 ReadCallBack 做的事情
    void OnTime()
    {
        ReadTimmerFd();
        RunTimerTask();
    } 

    void ReadTimmerFd()
    {
        uint64_t rd = 0;
        int ret = read(_timerFd, & rd, sizeof rd);
        if(ret < 0)
        {
            ERR_LOG("READ TIMERFD FAILED");
            abort();
        }

    }


    
    // TimrAdd
    // 多线程操作定时器 _tasks 本身也是有线程安全问题  我们这里也还是把定时器操作放给一个线程
    // 同样的 刷新也是
    void TimerAdd(uint64_t id, uint32_t delay, const TaskFunc& cb);
    void TimerRefresh(uint64_t id);
    void TimerCannel(uint64_t id);

    
    
    
    // 秒针总要滴答滴答走吧 执行任务了
    void RunTimerTask() // 应该每秒执行一次 相当于 秒针走了一次
    {
        // tick 环形走 走到哪里 释放哪里
        _tick = (_tick + 1) % _capacity;
        // 清空数组 就会把所有管理定时器对象 的 shared_ptr 释放掉
        _wheel[_tick].clear();
    }

    

    // 有线程安全的问题
    bool HasTimer(uint64_t id)
    {
        auto it = _timer.find(id); // 先找找这个定时任务有没有 找着了再刷新
        if(it == _timer.end()) 
        {
            std::cerr << "fresh not find" << std::endl;
            return false;
        }

        return true;
    }

private:
    void RemoveTimer(uint64_t id) // 删除   而且不能直接传进去  这时候就用到 bind
    {
        auto it = _timer.find(id); 
        if(it == _timer.end())
        {
            std::cerr << "remove not find" << std::endl;
            return;
        }

        _timer.erase(it);
    }


private:
    
    int _tick; //什么时候执行 tick  -- 秒针  走到哪里释放哪里 就相当于执行哪里的任务
    int _capacity; //表盘最大数量  --  其实就是最大延迟时间
    std::unordered_map<uint64_t, WeakTask> _timer;//哈希表  定时器 id , 和 weak, 注意这个 weak 也需要在hash 里面去掉
    std::vector<std::vector<PtrTask>> _wheel;  //二维数组
    // ************析构顺序    构造顺序**********

    int _timerFd;
    EventLoop *_loop;
    std::unique_ptr<Channel> _timerChannel;
};




class EventLoop
{
using Functor = std::function<void()>;
//1. 事件监控 Poller 模块
//   事件就绪 进行事件处理
//   (有可能没有事件 阻塞在这里 任务队列了里面的不能执行了)
//2. 执行任务队列里面的任务
//    
//    因为有坑因为 等待 文件描述符 IO 事件就绪, 导致执行流流程阻塞, 这时候 任务队列里面的任务将得不到执行
//    因此要有一个事件通知的东西, 唤醒事件监控的阻塞

public:
    EventLoop()
    :_threadId(std::this_thread::get_id())
    ,_eventfd_channel(new Channel(this, _eventfd))
    ,_eventfd(CreateEventfd())
    ,_timerWheel(this)
    {
        // 初始化
        // 创建出 eventfd  和 _channel
        
        // 给 eventfd 添加 可读事件回调函数， 读取 eventfd 事件通知次数
        _eventfd_channel->SetReadCallBack(std::bind(&EventLoop::ReadEventFd, this));
        // 启动 eventfd 的 读事件监控 
        _eventfd_channel->EnableRead();
    }
    void RunInLoop(const Functor &cb) // 判断 要执行的任务是否处于当前线程中, 选择
    {
        if(IsInLoop())
        {
            cb();
        }
        else
        {
            QueueInLoop(cb);
        }
    }
    
    
    void QueueInLoop(const Functor &cb)
    {
        // 加锁压入 注意 作用域
        {
            std::unique_lock<std::mutex> _lock(_mutex);
            _tasks.push_back(cb);
        }
        // 唤醒有可能因为没有事件就绪而导致的 epoll 阻塞
        // WeakUp(); 其实就是给 eventfd 写入一个数据  这样就不会再阻塞了 不管环境多少次, 一次就会拿完
    
        WeakUp();
    }

    bool IsInLoop()  //  用于是否是 eventloop 对应的线程 
    {
        if(std::this_thread::get_id() == _threadId)
        {
            return true;
        }
        return false;
    }
    void UpdateEvent(Channel* channel) { _poller.UpdateEvent(channel); } // 修改描述符事件监控
    void RemoveEvent(Channel* channel) { _poller.RemoveEvent(channel); }// 移除描述符的监控

    void RunAllTask()
    {
        std::vector<Functor> tmpTasks;
        // 任务全部取出来
        {
            std::unique_lock<std::mutex> _lock(_mutex);          
            tmpTasks.swap(_tasks);
        }
        // 遍历,然后逐个 执行
        for(auto& e: tmpTasks)
        {
            e();
        }

    }

    void Start()
    {
        // 三步走  事件监控 -> 就绪事件处理 // -> 执行任务   后续融合定时器
        while(1)
        {
            std::vector<Channel*> active;
            _poller.Poll(&active);
            // 事件监控什么时候添加的? 自己 的channel 里面调用 ReadAble 等等的添加的
            // 这里直接拿
            for(auto& e: active)
            {
                e->HandleEvent();
            }  

            RunAllTask();
        }
    }  

    static int CreateEventfd()
    {
        int ret = eventfd(0, FD_CLOEXEC | FNONBLOCK);
        if(ret < 0)
        {
            ERR_LOG("CREATE EVENTFD FAILED");
            return -1;
        }

        return ret;
    }

    void ReadEventFd()
    {
        uint64_t rd = 0;
        int ret = read(_eventfd, &rd, sizeof rd);
        if(ret < 0)
        {
            if(errno == EINTR || errno == EWOULDBLOCK)
            {
                DBG_LOG("EINTR");
                return; 
            }
            ERR_LOG("READEVENTFD FAILED");
            abort();
        }
    }

    void WeakUp()
    {
        uint64_t wt = 1;
        int ret = write(_eventfd, &wt, sizeof wt);
        if(ret < 0)
        {
            if(errno == EINTR || errno == EWOULDBLOCK)
            {
                DBG_LOG("EINTR");
                return; 
            }
            ERR_LOG("READEVENTFD FAILED");
            abort();
        }
    }

    void AssertInLoop()
    {
        assert(_threadId == std::this_thread::get_id());
    }


    void TimerAdd(uint64_t id, uint32_t delay, const TaskFunc &cb)
    {
        _timerWheel.TimerAdd(id, delay, cb);
    }


    void TimerRefresh(uint64_t id)
    {
        _timerWheel.TimerRefresh(id);
    }

    void TimerCannel(uint64_t id)
    {
        _timerWheel.TimerCannel(id);
    }


    bool HasTimer(uint64_t id)
    {
        return _timerWheel.HasTimer(id);
    }

private:
    Poller _poller;
    std::vector<Functor> _tasks;     // 如果是队列的话 一个个加锁, 我们这里用 vector , 再用一个置换, 置换过程进行加锁
    std::mutex _mutex;
    int _eventfd;   //唤醒 事件监控有可能导致的阻塞

//----

    // 如果执行的操作本就在 线程中, 就不需要压入队列了, 可以直接执行
    // 如果执行的操作不在 再加入线程池
    std::thread::id _threadId;
    std::unique_ptr<Channel> _eventfd_channel; // 管理 eventfd  , 注意析构函数里面 delete, 智能指针 unique
    // 还不完整, 还要 TimeQueue

    TimerWheel _timerWheel;
};



void Channel::Update()
{
    _loop->UpdateEvent(this);
}
  
  
void Channel::Remove()
{
    _loop->RemoveEvent(this);
}


void TimerWheel::TimerAdd(uint64_t id, uint32_t delay, const TaskFunc &cb)
{
    _loop->RunInLoop(std::bind(&TimerWheel::TimerAddInLoop, this, id, delay, cb));
}

void TimerWheel::TimerRefresh(uint64_t id)
{
    _loop->RunInLoop(std::bind(&TimerWheel::TimerRefreshInLoop, this, id));
}

void TimerWheel::TimerCannel(uint64_t id)
{
    _loop->RunInLoop(std::bind(&TimerWheel::TimerCannelInLoop, this, id));
}



class Any
{
private:
    class Holder
    {
    public:
        virtual ~Holder() {}
        virtual const std::type_info& Type() = 0;// 获取数据类型
        // 克隆   通过 any 构造 any 使用
        virtual Holder* Clone() = 0;
        // 针对当前子类对象自身, 克隆出一个新的子类对象
    };

    template<class T>
    class PlaceHolder : public Holder
    {
    public:
        PlaceHolder(const T val): _val(val) 
        {}

        virtual const std::type_info& Type()
        {
            return typeid(T);
        }

        virtual Holder* Clone()
        {
            return new PlaceHolder(_val);     
        }
    
        T _val;
    };
    
    Holder* _content;

private:
    Any& Swap(Any &other)
    {
        std::swap(_content, other._content);
        return *this;  // 主要是为了能够进行连续交换
    }

public:
    // 构造  空构造
    Any(): _content(nullptr) {}

    // 构造  模版函数  给数据来构造通用容器
    template<class T>
    Any(const T& val): _content(new PlaceHolder<T>(val)) {}

    // 构造  根据any 构造 any  (不能把人家保存的指针拷贝出来, 我们拷贝一下数据出来)
    Any(const Any& other): _content(other._content ? other._content->Clone() : nullptr) {}

    // 析构  销毁  都是 new 出来的 delete 掉就可以了
    ~Any()
    {
        if(_content) delete _content;
    }

    // 获取子类对象中保存的数据, 我们也不知道他返回的类型是什么, 模板函数
    // 返回子类对象 保存数据的指针
    // (想要获取的数据类型 必须和保存的数据类型一致)
    template<class T>
    T* Get()
    {
        assert(typeid(T) == _content->Type());
        return &(dynamic_cast<PlaceHolder<T>*>(_content))->_val;
    }


    // 想给保存的元素 或者 any 赋值  重载 =, 两个
    // swap  交换两个 any 对象, 交换一下 指针即可
    // 临时对象 释放的时候 原先保存的数据也就被释放掉了
    template<class T>
    Any& operator=(const T& val)
    {
        Any(val).Swap(*this);
        return *this;
    }

    // 临时对象 释放 原先 我们保存的值也就被释放掉了
    Any& operator=(const Any& other)
    {
        Any(other).Swap(*this);
        return *this;
    }
    
};


class Connection;


typedef enum
{
    DISCONECTED,
    CONNECTING,    // 过渡状态 待处理状态
    CONNECTED,     // 建立成功 各种设置已完成
    DISCONNECTING // 待关闭状态
}ConnStatus;



/*接口最多的模块了*/
class Connection : public std::enable_shared_from_this<Connection> // 这个类内部会生成一个当前对象的 weak_ptr , 从这个 weak_ptr 来产生自己的对象
{
using PtrConnection = std::shared_ptr<Connection>;
// 这四个用户设置的   服务器模块设置
using ConnectedCallBack = std::function<void(const PtrConnection&)>; // 阶段性回调函数 给外界操作的 都使用智能指针来进行操作
// 业务处理函数 不是事件处理函数
using MessageCallBack = std::function<void(const PtrConnection&, Buffer*)>;
// 关闭阶段的回调函数
using ClosedCallBack = std::function<void(const PtrConnection&)>;
// 任意事件 回调  使用者也许有别的要求 比如说刷新 Timequeue
using AnyEventCallBack = std::function<void(const PtrConnection&)>;

private:
    /*五个channel的事件的回调函数*/
    void HandleRead()
    {
        //1. 接收 socket 数据 放到缓冲区, 
        char buffer[65536];
        int ret = _socket.NonBlockRecv(buffer, 65535);
        if(ret < 0) 
        {
            // 错了, 怎么办? 直接关链接 明显不是
            return ShutDownInLoop();
        }
        else if(ret == 0) return; // 这里的等于 0 , 表示的是 没有读取到数据 并不是链接断开, 链接断开返回的是 -1, 这是我们封装过的接口 
        
        _in_buffer.WriteAndPush(buffer, ret); // 只写入实际接收到的数据

        
        //2. 调用 Message 进行业务处理
        if(_in_buffer.ReadAbleSize() > 0)
        {
            return _message_call_back(shared_from_this(), &_in_buffer);
        }
        // shared_from_this() 就是从当前对象自身获取自身的 shared_ptr 的管理对象
        // 但是也不是想用就用的 需要继承一个类模版
    }
    
    void HandleWrite()
    {
        // outbuffer 的可读数据 就是可发送数据
        // 如果当前是链接待关闭状态 有数据 发送完数据释放链接 没有数据则直接释放
        
        
        ssize_t ret = _socket.NonBlockSend(_out_buffer.ReadPosition(), _out_buffer.ReadAbleSize());
        if(ret < 0)
        {
            // 发送错误就要关闭链接了
            if(_out_buffer.ReadAbleSize() > 0)
            {
                _message_call_back(shared_from_this(), &_out_buffer);
                // 这里就要实际关闭掉了 不能绕圈再绕回来了
            }
            // 刷新活跃度要在 Handler Read 之后 
            return ReleaseInLoop();
        }

        _out_buffer.MoveReadOffset(ret); //  千万不要忘了 读往后偏移
    
        if(_out_buffer.ReadAbleSize() == 0 )
        {
            _channel.DisableWrite();
            if(_status == DISCONNECTING)
            {
                return Release();
            }
        }
        
        // 各种细节很多的
        
    }

    void HandleError()
    {
        HandleClose();
    }


    void HandleClose()
    {
        // 一旦挂断 就什么都做不了了 有数据处理 一下, 没有数据 直接挂断了
        if(_out_buffer.ReadAbleSize() > 0)
        {
            _message_call_back(shared_from_this(), &_out_buffer);
            // 这里就要实际关闭掉了 不能绕圈再绕回来了
        }
            // 刷新活跃度要在 Handler Read 之后 
        return Release();
    }
    void HandleAnyEvent()
    {
        //1. 刷新链接活跃度  2\. 执行使用者设置的回调
        if(_enableInactiveRelease == true)
        {
            _loop->TimerRefresh(_conId);
        }

        if(_event_callback)
        {
            _event_callback(shared_from_this());
        }
    }

    /*还没完*/
    //closeCallBack 


    // 对于链接的操作 给 放到 task队列里面操作
   
    
    
    
   
    //void Release();  // 实际的释放接口 

   
    // 链接建立设置后 进行 channel 回调设置 启动读监控 调用 阶段性回调
    void EstablishedInLoop() // 专门向外提供 Disconnecting 状态处理的处理
    // 获取联机之后 设置回调 启动读监控
    {
        //1. 修改链接状态
        assert(_status == CONNECTING); //上层必须是半连接的
        _status = CONNECTED;
        // 一旦启动读事件就有可能会立即触发读事件 如果这时候启动非活跃链接销毁
        // 放到构造函数里面 销毁任务找不着
        
        //2. 启动读事件监控
        _channel.EnableRead();
        //3. 调用回调
        if(_connected_call_back) _connected_call_back(shared_from_this());
    }

    void ReleaseInLoop()
    {

        if (_status == DISCONECTED)
            return;

        // 修改链接状态  
        _status = DISCONECTED;
        // 移除事件监控
        _channel.Remove();
        // 关闭描述符
        _socket.Close();
        // 从定时器里面销毁任务
        if(_loop->HasTimer(_conId)) CannelInActiveInLoop();
        // 调用关闭回调
        if(_close_callback) _close_callback(shared_from_this());
        // 移除服务器内部的链接信息
        // 避免先移除 所以 先调用用户的
        if(_serverClosedCallback) _serverClosedCallback(shared_from_this());
    }

    void SendInLoop(const char* data, size_t len) // 不是实际的发送 只是放到发送缓冲区里面
    {
        if(_status == DISCONECTED) return;

        _out_buffer.WriteAndPush(data, len);
        if(_channel.WriteAble() == false)
        {
            _channel.EnableWrite();
        }
    }

    void ShutDownInLoop()   // 被封装的一层
    {
        // 不是真正的释放接口 看看还有没有数据待发送
        _status = DISCONNECTING; // 等待输出缓冲区发送完毕再关闭
        if(_in_buffer.ReadAbleSize() > 0) 
        {
            if(_message_call_back) _message_call_back(shared_from_this(), &_in_buffer);
        }

        if(_out_buffer.ReadAbleSize() > 0) 
        {
            if(_channel.WriteAble() == false)
            {
                _channel.EnableWrite();
            }
        }

        // 还有一件事  上层处理不完也要释放掉 就给你一次机会 这里都要关闭
        if(_out_buffer.ReadAbleSize() == 0)
        {   
            Release();
        }
    }

    void EnableAIctiveInLoop(int sec)
    {
        // 修改标志  
        _enableInactiveRelease = true;
        // 添加定时任务  如果添加销毁任务已经存在? 延迟一下即可
        
        // 如果不存在 就 新增定时销毁任务

        _loop->TimerAdd(_conId, sec, std::bind(&Connection::ReleaseInLoop, this));
    }

    void CannelInActiveInLoop()
    {
        _enableInactiveRelease = false;
        if(_loop->HasTimer(_conId)) 
            return _loop->TimerCannel(_conId);
    }

    void UpgardeInLoop(const Any& context
                      ,const ConnectedCallBack& connect
                      ,const MessageCallBack& msg
                      ,const ClosedCallBack& closed
                      ,const AnyEventCallBack& event)
    {
        _context = context;
        SetConnectedCallBack(connect);
        SetMessageCallBack(msg);
        SetClosedCallBack(closed);
        SetAnyEventCallBack(event);
    }
    


public:
    // 构造 析构
    Connection(EventLoop* loop, uint64_t id, int sockfd):
    _loop(loop)
    ,_conId(id)
    ,_sockfd(sockfd)
    ,_enableInactiveRelease(false)
    ,_status(CONNECTING)
    ,_channel(loop, _sockfd)
    ,_socket(sockfd)
    {
        _channel.SetCloseCallBack(std::bind(&Connection::HandleClose, this));
        _channel.SetEventCallBack(std::bind(&Connection::HandleAnyEvent, this));
        _channel.SetReadCallBack(std::bind(&Connection::HandleRead, this));
        _channel.SetWriteCallBack(std::bind(&Connection::HandleWrite, this));
        _channel.SetErrorCallBack(std::bind(&Connection::HandleError, this));
    
        // 注意 启动读事件监控千万不要在这里
    }
    //建立
    void Established()
    {
        _loop->RunInLoop(std::bind(&Connection::EstablishedInLoop, this));
    }

    // 发送
    void SendMessage(const void* data, size_t len)
    {
        if (len == 0) return;
        // 传入来的 Buffer的 实际发送的时候有可能被释放掉了
        // 异步执行前复制数据，并持有连接，避免调用者缓冲区或连接提前销毁。
        std::string message(static_cast<const char*>(data), len);
        auto self = shared_from_this();
        _loop->RunInLoop([self, message]() {
            self->SendInLoop(message.data(), message.size());
        });
    }
    // 关闭  对外的一个接口  先判断有没有数据待处理
    void ClosedConnection()
    {
        _loop->RunInLoop(std::bind(&Connection::ShutDownInLoop, this));
    }
    // 启动和取消非活跃
    void EnableInActiveConnection(int sec)
    {
        _loop->RunInLoop(std::bind(&Connection::EnableAIctiveInLoop, this, sec));
    }
    void DisAbleAceiveConenction()
    {
        _loop->RunInLoop(std::bind(&Connection::CannelInActiveInLoop, this));
    }
    // 协议切换   重置上下文 和 阶段性处理函数
    void Update(const Any& context
                ,const ConnectedCallBack& connect
                ,const MessageCallBack& msg
                ,const ClosedCallBack& closed
                ,const AnyEventCallBack& event)
    {
        // 不是线程安全的  
        // 进行协议切换 就是 把协议压入任务队列
        // 必须立即被执行 放到线程内
        _loop->AssertInLoop();
        _loop->RunInLoop(std::bind(&Connection::UpgardeInLoop, this, context, connect, msg, closed, event));
    }

    void Release()
    {
        _loop->QueueInLoop(std::bind(&Connection::ReleaseInLoop, this));
    }

public:
    // 获取 private 成员
    int GetFd() {return _sockfd; }
    uint64_t GetId() {return _conId; }
    // 获取链接状态 具体是什么不重要 主要是是否处于链接状态
    bool GetConnStatus() {return _status == CONNECTED; }
    // 设置上下文
    void SetContest(Any context) {_context = context ;}
    // 获取上下文  注意返回的是指针 修改的是同一个 而不是拷贝
    Any* GetContest() {return &_context; }
    // 四个回调函数的设置
    void SetConnectedCallBack(const ConnectedCallBack& cb)
    {
        _connected_call_back = cb;
    }
    void SetMessageCallBack(const MessageCallBack& cb)
    {
        _message_call_back = cb;
    }
    void SetClosedCallBack(const ClosedCallBack& cb)
    {
        _close_callback = cb;
    }
    void SetAnyEventCallBack(const AnyEventCallBack & cb)
    {
        _event_callback = cb;
    }

    
    void SetServerClosedCallBack(const ClosedCallBack& cb)
    {
        _serverClosedCallback = cb;
    }




private:
    uint64_t _conId;    // 唯一id
    int _sockfd;        // 链接关联的文件描述符
    Socket _socket;     // 链接管理
    Channel _channel;   // 事件管理
    EventLoop* _loop;
    ConnStatus _status; // 链接状态   链接处于什么状态? 关闭链接的时候 缓冲区数据

    Buffer _in_buffer;  // 输入缓冲区 
    Buffer _out_buffer; // 输出缓冲区

    // 不同协议 上次处理了一半 , 等数据来了再处理, 但是处理到哪里了呢?
    // 如果不处理 一起再处理 也不合理 重复处理了
    // 但是协议有不同格式

    Any _context; //  请求处理的上下文

    bool _enableInactiveRelease; // 链接是否启动非活跃链接判断标志 , 默认是 false
    uint64_t _timerId;    // 定时器 Id, 我们要刷新活跃度, 设置定时任务是唯一的 必须是唯一的, 我们就用这个链接 Id 了
    // 回调函数管理   注意注意 这里的意思是某个阶段的处理函数的管理
    ConnectedCallBack _connected_call_back;
    MessageCallBack _message_call_back;
    ClosedCallBack _close_callback;
    AnyEventCallBack _event_callback;
    //组件内 链接关闭回调-- 组件内 会管理所有的链接 一旦某个链接要关闭
    //就应该从管理的地方移除信息  
    //Connection 都是通过智能指针来管理的  只要服务器里面的管理的不释放 用于不会释放 , 一但是这里释放了, 才会被释放
    ClosedCallBack _serverClosedCallback;
};
// Connecttion 提供的接口是给组件使用者使用的 不给用户自己用 因为要解决线程安全的问题 让EventLoop 去操作

// Acceptor 模块
class Acceptor
{
using AcceptCallBack = std::function<void(int)>;
private:
    void HandleRead()  /*监听套接字 读事件处理函数*/
    {
        // 获取新链接
        int newfd = _socket.Accept();
        if(newfd < 0) 
        {
            ERR_LOG("ACCEPT FAILED!");
            return;
        }
        // 调用Accept回调
        
        if(_acceptCallBack) _acceptCallBack(newfd);
    }

    int CreateServer(uint16_t port)
    {
        int ret = _socket.CreateServer(port);
        assert(ret);

        return _socket.Fd();
    }

public:
    // 构造
    Acceptor(EventLoop* loop, int port):_loop(loop)
    ,_socket(CreateServer(port)), _channel(loop, _socket.Fd())
    {
        // _channel ? 怎么初始化  fd 哪里来
        
        _channel.SetReadCallBack(std::bind(&Acceptor::HandleRead, this));
        
        
    }
    // 注意 启动监控比设置回调早  就会导致问题 回调没有 什么都没做 而且也没关闭
    // 所以 需要注意一下 不能把启动读事件监控 放在构造 里面 必须在设置构造之后
    // 否则可能导致启动监控后 立即有事件 回调函数还没设置

    void Listen()
    {
        _channel.EnableRead(); 
    }

    // 
    void SetAcceptCallBack(const AcceptCallBack &cb)
    {
        _acceptCallBack = cb;
    }

private:    
    Socket _socket; // 监听套接字
    EventLoop* _loop; // 事件监控
    Channel _channel; // 事件管理  监听套接字只有可读事件
    AcceptCallBack _acceptCallBack;

};


class LoopThread
{
public: 
    LoopThread():
    _loop(nullptr)
    ,_thread(std::thread(&LoopThread::ThreadEntry, this))
    {}


    EventLoop* GetLoop()
    {
        // 返回对象指针
        // 但是如果 这里 _loop 没有实例化 这里拿到就不合适了
        // 所以 加两个
        
        // 为空的时候阻塞 一直到 不为空的时候再返回
        EventLoop *loop = nullptr;
        {
            std::unique_lock<std::mutex> lock(_mutex);
            _cond.wait(lock, [this](){return _loop != nullptr; });
            loop = _loop;        
        }
        return loop;

    }

private:
    void ThreadEntry() /*入口函数*/
    {
        // 实例化  并且开始运行 EventLoop -> Start() 死循环
        EventLoop loop; //  为什么不 new, 因为 想让 loop 声明随这个 loopthread , 这个 loopthread 应该是一直在死循环的
        {
            std::unique_lock<std::mutex> lock(_mutex);
            _loop = &loop;   
            _cond.notify_all();  // 别忘了唤醒
        }

        loop.Start();  // 里面在死循环
    }
private:
    std::thread _thread;
    // 注意 EventLoop 不能在这里实例化 应该是在线程里面实例化
    EventLoop* _loop;

    // 实现 _loop 创建 和 获取的同步关系
    std::mutex _mutex;
    std::condition_variable _cond;
};


class LoopThreadPool
{

public:
    LoopThreadPool(EventLoop* baseloop):_threadCount(0), _nextIdx(0)
    ,_baseloop(baseloop)
    {}

    void SetThreadCount(int count) 
    {
        _threadCount = count;
    }

    void Create()
    {
        // 调整大小   创建线程   创建对象(会阻塞的)
        // 只要 baseloop 不启动 也就不存在安全问题了
        if(_threadCount > 0)
        {
            _threads.resize(_threadCount);
            _loops.resize(_threadCount);

            for(int i = 0; i < _threadCount; i++)
            {
                _threads[i] = new LoopThread();
                _loops[i] = _threads[i]->GetLoop();
            }
        }

        return;
    }

    EventLoop *NextLoop()
    {
        if(_threadCount == 0) return _baseloop;

        _nextIdx = (_nextIdx + 1) % _threadCount;
        return _loops[_nextIdx];
    }

private:
    int _threadCount;
    int _nextIdx;
    EventLoop *_baseloop;

    std::vector<LoopThread*> _threads;
    std::vector<EventLoop*> _loops;

};

using PtrConnection = std::shared_ptr<Connection>;

class TcpServer
{
using Functor = std::function<void()>;

using PtrConnection = std::shared_ptr<Connection>;
// 这四个用户设置的   服务器模块设置
using ConnectedCallBack = std::function<void(const PtrConnection&)>; // 阶段性回调函数 给外界操作的 都使用智能指针来进行操作
// 业务处理函数 不是事件处理函数
using MessageCallBack = std::function<void(const PtrConnection&, Buffer*)>;
// 关闭阶段的回调函数
using ClosedCallBack = std::function<void(const PtrConnection&)>;
// 任意事件 回调  使用者也许有别的要求 比如说刷新 Timequeue
using AnyEventCallBack = std::function<void(const PtrConnection&)>;



public:
    TcpServer(uint16_t port):
    _port(port)
    ,_conId(0)
    ,_enableInactiveRelease(false) // 注意是先 EventLoop 初始化再Acceptor
    ,_acceptor(&_baseloop, port)
    ,_pool(&_baseloop)
    {
        _acceptor.SetAcceptCallBack(std::bind(&TcpServer::NewConnection, this , std::placeholders::_1));
        _acceptor.Listen();
    }


    void SetThreadCount(int count) {return _pool.SetThreadCount(count); }

    // 设计回调

    //

    void RunAfter(const Functor& task, int delay)
    {
        _baseloop.RunInLoop(std::bind(&TcpServer::RunAfterInLoop, this, task, delay));
    }

    void Start()
    {
        _pool.Create();
        _baseloop.Start();
    }

    void RemoveConnection(const PtrConnection &conn)
    { 
        _baseloop.RunInLoop(std::bind(&TcpServer::RemoveConnectionInLoop, this, conn));
    }


    void SetConnectedCallBack(const ConnectedCallBack& cb)
    {
        _connected_call_back = cb;
    }
    void SetMessageCallBack(const MessageCallBack& cb)
    {
        _message_call_back = cb;
    }
    void SetClosedCallBack(const ClosedCallBack& cb)
    {
        _close_callback = cb;
    }
    void SetAnyEventCallBack(const AnyEventCallBack & cb)
    {
        _event_callback = cb;
    }


    void EnableInactiveRelease(uint32_t timeout)
    {
        _timeout = timeout;
        _enableInactiveRelease = true;
    }

    


private:
    // 为新链接 构造一个 Connection 进行管理
    void NewConnection(int fd)
    {
        _conId++;
        PtrConnection conn(new Connection(_pool.NextLoop(), _conId, fd));
        conn->SetConnectedCallBack(_connected_call_back);
        conn->SetClosedCallBack(_close_callback);
        conn->SetAnyEventCallBack(_event_callback);
        conn->SetMessageCallBack(_message_call_back);

        conn->SetServerClosedCallBack(std::bind(&TcpServer::RemoveConnection, this, std::placeholders::_1));

        if(_enableInactiveRelease) conn->EnableInActiveConnection(_timeout);
    
        conn->Established(); // 就绪初始化
        _conns.insert({_conId, conn});
    }
    // remove Connection, 从管理 的 Connection 的移除连接信息
    // 线程安全 必须放到 任务队列里面操作


    void RemoveConnectionInLoop(const PtrConnection & conn)
    {
        int id = conn->GetId();
        auto it = _conns.find(id);

        if(it != _conns.end())
        {
            _conns.erase(it);
        }
        
    }


    // 线程安全
    void RunAfterInLoop(const Functor& task, int delay)
    {
        _conId ++;
        _baseloop.TimerAdd(_conId, delay,  task);
    }


private:
    // 自动增长的链接 id
    uint64_t _conId;  
    uint16_t _port;
    // 监听套接字 管理对象
    
    // baseloop 对象  这是我们主线程的 loop
    EventLoop _baseloop;
    // 从属线程线程池
    LoopThreadPool _pool;
    Acceptor _acceptor;
    // 管理所有连接的对象
    std::unordered_map<int, PtrConnection> _conns;
    // 设置的回调函数
    ConnectedCallBack _connected_call_back;
    MessageCallBack _message_call_back;
    ClosedCallBack _close_callback;
    AnyEventCallBack _event_callback;

    ClosedCallBack _serverClosedCallback;
    // 非活跃链接 操作 
    // timeout    enable_InActive.. 标志
    uint32_t _timeout;
    bool _enableInactiveRelease;
    // 启动定时任务  RunAfter
    // 用于添加一个定时任务
};

class NetWork
{
public:
    NetWork()
    {
        signal(SIGPIPE, SIG_IGN);
    }
};

static NetWork nw;