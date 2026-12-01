#pragma once

#include <string>
#include <vector>
#include <sys/stat.h>
#include <unordered_map>
#include <fstream>
#include <iostream>
#include <regex>
#include "../Server.hpp"


std::unordered_map<std::string, std::string> _mimeMsg({
            {".aac",        "audio/aac"},
            {".abw",        "application/x-abiword"},
            {".arc",        "application/x-freearc"},
            {".avi",        "video/x-msvideo"},
            {".azw",        "application/vnd.amazon.ebook"},
            {".bin",        "application/octet-stream"},
            {".bmp",        "image/bmp"},
            {".bz",         "application/x-bzip"},
            {".bz2",        "application/x-bzip2"},
            {".csh",        "application/x-csh"},
            {".css",        "text/css"},
            {".csv",        "text/csv"},
            {".doc",        "application/msword"},
            {".docx",       "application/vnd.openxmlformats-officedocument.wordprocessingml.document"},
            {".eot",        "application/vnd.ms-fontobject"},
            {".epub",       "application/epub+zip"},
            {".gif",        "image/gif"},
            {".htm",        "text/html"},
            {".html",       "text/html"},
            {".ico",        "image/vnd.microsoft.icon"},
            {".ics",        "text/calendar"},
            {".jar",        "application/java-archive"},
            {".jpeg",       "image/jpeg"},
            {".jpg",        "image/jpeg"},
            {".js",         "text/javascript"},
            {".json",       "application/json"},
            {".jsonld",     "application/ld+json"},
            {".mid",        "audio/midi"},
            {".midi",       "audio/x-midi"},
            {".mjs",        "text/javascript"},
            {".mp3",        "audio/mpeg"},
            {".mpeg",       "video/mpeg"},
            {".mpkg",       "application/vnd.apple.installer+xml"},
            {".odp",        "application/vnd.oasis.opendocument.presentation"},
            {".ods",        "application/vnd.oasis.opendocument.spreadsheet"},
            {".odt",        "application/vnd.oasis.opendocument.text"},
            {".oga",        "audio/ogg"},
            {".ogv",        "video/ogg"},
            {".ogx",        "application/ogg"},
            {".otf",        "font/otf"},
            {".png",        "image/png"},
            {".pdf",        "application/pdf"},
            {".ppt",        "application/vnd.ms-powerpoint"},
            {".pptx",       "application/vnd.openxmlformats-officedocument.presentationml.presentation"},
            {".rar",        "application/x-rar-compressed"},
            {".rtf",        "application/rtf"},
            {".sh",         "application/x-sh"},
            {".svg",        "image/svg+xml"},
            {".swf",        "application/x-shockwave-flash"},
            {".tar",        "application/x-tar"},
            {".tif",        "image/tiff"},
            {".tiff",       "image/tiff"},
            {".ttf",        "font/ttf"},
            {".txt",        "text/plain"},
            {".vsd",        "application/vnd.visio"},
            {".wav",        "audio/wav"},
            {".weba",       "audio/webm"},
            {".webm",       "video/webm"},
            {".webp",       "image/webp"},
            {".woff",       "font/woff"},
            {".woff2",      "font/woff2"},
            {".xhtml",      "application/xhtml+xml"},
            {".xls",        "application/vnd.ms-excel"},
            {".xlsx",       "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet"},
            {".xml",        "application/xml"},
            {".xul",        "application/vnd.mozilla.xul+xml"},
            {".zip",        "application/zip"},
            {".3gp",        "video/3gpp"},
            {".3g2",        "video/3gpp2"},
            {".7z",         "application/x-7z-compressed"}
        });
//
std::unordered_map<int, std::string> _statuMsg({
            {100,  "Continue"},
            {101,  "Switching Protocol"},
            {102,  "Processing"},
            {103,  "Early Hints"},
            {200,  "OK"},
            {201,  "Created"},
            {202,  "Accepted"},
            {203,  "Non-Authoritative Information"},
            {204,  "No Content"},
            {205,  "Reset Content"},
            {206,  "Partial Content"},
            {207,  "Multi-Status"},
            {208,  "Already Reported"},
            {226,  "IM Used"},
            {300,  "Multiple Choice"},
            {301,  "Moved Permanently"},
            {302,  "Found"},
            {303,  "See Other"},
            {304,  "Not Modified"},
            {305,  "Use Proxy"},
            {306,  "unused"},
            {307,  "Temporary Redirect"},
            {308,  "Permanent Redirect"},
            {400,  "Bad Request"},
            {401,  "Unauthorized"},
            {402,  "Payment Required"},
            {403,  "Forbidden"},
            {404,  "Not Found"},
            {405,  "Method Not Allowed"},
            {406,  "Not Acceptable"},
            {407,  "Proxy Authentication Required"},
            {408,  "Request Timeout"},
            {409,  "Conflict"},
            {410,  "Gone"},
            {411,  "Length Required"},
            {412,  "Precondition Failed"},
            {413,  "Payload Too Large"},
            {414,  "URI Too Long"},
            {415,  "Unsupported Media Type"},
            {416,  "Range Not Satisfiable"},
            {417,  "Expectation Failed"},
            {418,  "I'm a teapot"},
            {421,  "Misdirected Request"},
            {422,  "Unprocessable Entity"},
            {423,  "Locked"},
            {424,  "Failed Dependency"},
            {425,  "Too Early"},
            {426,  "Upgrade Required"},
            {428,  "Precondition Required"},
            {429,  "Too Many Requests"},
            {431,  "Request Header Fields Too Large"},
            {451,  "Unavailable For Legal Reasons"},
            {501,  "Not Implemented"},
            {502,  "Bad Gateway"},
            {503,  "Service Unavailable"},
            {504,  "Gateway Timeout"},
            {505,  "HTTP Version Not Supported"},
            {506,  "Variant Also Negotiates"},
            {507,  "Insufficient Storage"},
            {508,  "Loop Detected"},
            {510,  "Not Extended"},
            {511,  "Network Authentication Required"},

        });
//




class Util
{
public:
    // 读文件  
    static bool ReadFile(const std::string &filename, std::string* buffer)
    {
        // 我们这里就读文件的所有内容  放到一个 string 或者 Buffer 里面
    
        std::ifstream ifs(filename, std::ios::binary); // 文件名  打开方式 二进制打开
        if(ifs.is_open() == false)
        {
            // LOG
            printf("OPEN %s FILE FAILED!", filename.c_str());
            return false;
        }

        // 打开成功 就读取出来   我们要知道 文件的大小 ifs read
        // 先把 偏移 移动到 文件末尾 拿到大小
        // seekg ifs.end()
        size_t fsize = 0;
        ifs.seekg(0, ifs.end);
        fsize = ifs.tellg();  
        ifs.seekg(0, ifs.beg);
        buffer->resize(fsize);
        // 如果用一个 string 转移 其实是有点大的  两个都要占空间 对内存消耗比较大的 转移消耗就是比较大的

        ifs.read(&((*buffer)[0]), fsize);
        if(ifs.good() == false)
        {
            printf("READ %s FILE FAILED!", filename.c_str());
            return false;
        }

        ifs.close();  //记得关闭
        return true;
    }
    // 写文件
    static bool WriteFile(const std::string &filename,  const std::string &buf)
    {
        std::ofstream ofs(filename.c_str(), std::ios::binary | std::ios::trunc);
        if(ofs.is_open() == false)
        {
            printf("OPEN %s FILE FAILED!", filename.c_str());
            return false;
        }

        ofs.write(buf.c_str(), buf.size());
        if(ofs.good() == false) 
        {
            printf("WRITE %s FILE FAILED!", filename.c_str());
            return false;
        }
        ofs.close();
        return true;
    }
    // url 编码
    static std::string UrlEncode(const std::string& url, bool convertSpaceToPlus)
    {
        // 编码 URL 中资源路径 与 查询字符串中特殊字符 与 HTTP 请求中特殊字符产生歧义
        // 编码格式:  将特殊字符 的 Ascii 值, 转化为两个 16 进制字符 前缀 %,  c++ c%2B%2B
        // 有几个绝对不编码的特殊字符(无特殊含义): . - _ ~ 字符和数字 RFC3986 中规定的
        // RFC3986 规定 编码格式 是 %HH
        // W3C 文档规定, 查询字符串里面的 空格, 需要被转化为 + , 解码就是 + 转 " "
        std::string res;
        for(auto& c : url)
        {
            if(c == '.' || c=='_' || c == '-' || c == '~' || isalnum(c))
            {
                res += c;
                continue;
            }
            // 正常转换  数字或者字母字符不需要转换  否则要编码了
            // isalpha   isdigit   isalnum  是否是 字母(含大写) 和 数字

            if(c == ' ' && convertSpaceToPlus)
            {
                res += '+';
                continue;
            }
            // 剩下的都要编码的   根据编码规则来即可  \0 也算一个
            char tmp[4];
            snprintf(tmp, 4 ,"%%%02X", c);  // %x 2b   %X 2B    snprintf 格式化字符串 放到一个空间里面 fprintf 
            res += tmp;
        }
        
        return res;
    }

    // url 解码
    static std::string UrlDecode(const std::string& url, bool convertSpaceToPlus)
    {
        // 遇到 %. 则将紧随其后的 2 个字符 转化为柱子, 第一个数字 左移 4 位, 然后 加上 第二个数字 
        
        std::string res;
        for(int i = 0; i < url.size(); i++)
        {
            if(url[i] == '+' && convertSpaceToPlus)
            {
                res += " ";
                continue;
            }

            if(url[i] == '%' && i + 2 < url.size())
            {
                std::string tmp;
                tmp = tmp + url[i + 1] + url[i + 2];
                i += 2;
                char v = std::stoi(tmp, nullptr, 16);
                res += v;
                
                continue; 
            }

            res += url[i];
        }

        return res;
    }
    // 响应状态码 描述信息
    static std::string StatuDesc(int statu)
    {
        


        auto it = _statuMsg.find(statu);
        if(it != _statuMsg.end())
        {
            return it->second;
        }

        return "Unknown";
    }
    // 文件后缀名 获取 mime
    static std::string ExtMime(const std::string &filename)
    {
        
        size_t pos = filename.find_last_of('.');
        if(pos == std::string::npos)
        {
            return "application/octet-stream" ; // 没有扩展名  返回二进制流
        }

        std::string ext = filename.substr(pos);
        
        auto it = _mimeMsg.find(ext);
        if(it != _mimeMsg.end())
        {
            return it->second;
        }

        return "application/octet-stream";

    }
    // 判断文件是否是一个目录
    static bool IsDirectory(const std::string& filename)
    {
        // man 2 stat  传入文件名 获取属性结构体  里面有一个 成员 st_mode 表示属性  怎么使用 & S-IFMT 看看是什么 
        // stat.h  里面有一个宏  S_ISDIR() 
        struct stat st;
        int ret = stat(filename.c_str(), &st);
        if(ret < 0)
        {
            return false;
        }

        return S_ISDIR(st.st_mode);

    }
    // 判断是否是一个普通文件
    static bool IsRegular(const std::string& filename)
    {
        struct stat st;
        int ret = stat(filename.c_str(), &st);
        if(ret < 0)
        {
            return false;
        }

        return S_ISREG(st.st_mode);
    }
    // http 请求的资源路径有效性判断
    static bool VaildPath(const std::string& path)
    {
        // /index  / 是相对根目录， 映射的是服务器的某个子目录 意味着这个目录下的文件才能被请求
        // 客户端只能请求 相对根目录中的资源 其他地方的资源不予理会
        // 有的坏蛋 /../login

        // 遇到 .. 就 减 1 操作 只能得到 这么一个
        // 思想就是计算目录深度  以  /  为间隔 进行字符串的分割
        // 根据有多少子目录 计算目录深度有多少层 深度不能 < 0
        // 注意 -- 的时候 有任意一层 去根目录外面了 都不合理
        int level = 0;
        std::vector<std::string> subDir;
        
        Util::Split(path, "/", &subDir);
        for(auto& dir : subDir)
        {
            if(dir == "..")
            {
                level--;
                if(level < 0) return false;
                continue;
            }
            level++;
        }

        return true;
    }
    
    // 字符串分割函数 **
    
    static size_t Split(const std::string &src, const std::string &sep
    , std::vector<std::string> *array)
    {
        // 返回子串的数量
        int offset = 0;
        // 思想就是 不断查找  find() 子串 和 offset 处开始向后查找, 返回出现的位置
        // 每次找的时候 从偏移量之后去找
    
        // abc,,,,def,

        while(offset < src.size())
        {
            size_t pos = src.find(sep, offset);
            if(pos == std::string::npos)
            {
                // 没找到 不用 分割了 从其实位置开始 都是子串
                array->push_back(src.substr(offset));
                return array->size();
            }
            
            // if(pos == src.size()) break;
            
            if(pos == offset) 
            {
                offset = pos + sep.size();
                continue;
            }
            array->push_back(src.substr(offset, pos - offset));
            offset = pos + sep.size(); // 注意 是 size 
            
            // 如果 , 是最后一个 怎么办? 进不来了
            // 测试 一下 试试看
            // 有 ,,,,, / 出现空的  截取的子串长度是 0, 完全没有必要当成一个子串
        }
        
        return array->size();
    }
};


// HttpRequest 模块
// 存储 Http 请求信息要素 提供简单功能性接口
// 请求行： 请求方法  url 协议版本
// url: 资源路径, 查询字符串
// GET /search?word=c++&en=utf8 HTTP/1.1
// 请求头部
// 空行
// 正文

// 功能性接口:
// 1. 将成员变量设置为公有成员 便于直接访问
// 2. 提供查询字符串以及头部字段 的 单个查询和 获取, 插入功能  因为中间是键值对的形式
// 3. 获取正文长度  这个东西也很重要 因为我们要明确知道 请求多少行
// 4. 判断长连接和短连接  Connection 字段
// 这些也就够了  但是我还要再添加 信息 std::smatch
// 正则表达式  regex  来进行解析 HTTP 请求头字符串
// smatch 保存所提取的所有数据 比如 /serach/1234? 我想要这个数字

class HttpRequest
{
public:
    // 查询和插入 头部字段
    void SetHeader(const std::string &key, const std::string &val)
    {
        _headers.insert(std::make_pair(key, val));
    }

    bool HasHeader(const std::string& key) const 
    {
        auto it = _headers.find(key);
        if(it != _headers.end())
            return true;

        return false;
    }

    std::string GetHeader(const std::string &key) const 
    {
        auto it = _headers.find(key);
        if(it != _headers.end())
            return it->second;

        return "";
    }

    void SetParam(const std::string &key, const std::string &val)
    {
        _params.insert(std::make_pair(key, val));
    }

    bool HasParam(const std::string& key)
    {
        auto it = _params.find(key);
        if(it != _params.end())
            return true;

        return false;
    }

    std::string GetParam(const std::string &key)
    {
        auto it = _params.find(key);
        if(it != _params.end())
            return it->second;

        return "";
    }

    size_t ContentLenth()
    {
        bool ret = HasHeader("Content-Length");
        if(ret == false)
        {
            return 0;
        }

        std::string clen = GetHeader("Content-Length");
        return std::stol(clen);
    }

    bool Close() const   // 长短链接
    {
        // 没有 Connection  , || close  短链接
        // 否则都是长链接

        if(HasHeader("Connection") == true && GetHeader("Connection") == "keep-alive")
            return true;
        
        return false;
    }

    // 再加一个接口  Reset  放在上下文里面 不重置的话, 可能会对下一次处理有影响
    void Reset()
    {
        _method.clear();
        _path.clear();
        _version = "HTTP/1.1";
        _body.clear();

        std::smatch matches;
        _matches.swap(matches);

        _headers.clear();
        _params.clear();
    }
public:
    std::string _method;
    std::string _path;
    std::string _version = "HTTP/1.1";
    std::string _body;
    std::smatch _matches; // 资源路径正则提取的数据
    std::unordered_map<std::string, std::string> _headers;
    std::unordered_map<std::string, std::string> _params; // 查询字符串
};

// HttpResponse
// 存储 Http 响应信息要素
// 1.状态码 2. 版本 3. 描述信息
// 其实只需 1. 状态码
// 2. 头部字段
// 3. 响应正文
// 4. 重定向信息!!!  是否进行了重定向标志, 重定向路径

// 功能性接口:
// 1. 为了便于成员的新增 查询 获取 公有成员设置
// 2. 头部字段新增 查询 获取
// 3. 正文的设置
// 4. 重定向设置
// 5. 长短链接判断

class HttpResponse
{
public:
    // 构造函数  这个还是要有构造函数的
    HttpResponse():
    _isRedirect(false)
    ,_statu(200)
    {}

    HttpResponse(int status):
    _isRedirect(false)
    ,_statu(status)
    {}

    void ReSet()
    {
        _statu = 200;
        _body.clear();
        _headers.clear();

        _isRedirect = false;
        _redirectUrl.clear();
    }

    void SetHeader(const std::string &key, const std::string &val) 
    {
        _headers.insert(std::make_pair(key, val));
    }
    std::string GetHeader(const std::string &key) const 
    {
        auto it = _headers.find(key);
        if(it != _headers.end())
            return it->second;

        return "";
    }
    bool HasHeader(const std::string &key) const 
    {
        auto it = _headers.find(key);
        if(it != _headers.end())
            return true;

        return false;
    }

    void SetContent(const std::string &body, const std::string &type)
    {
        _body = body;
        // content type
        SetHeader("Content-Type", type);
    }

    void SetRedirect(const std::string &url, int statu = 302)
    {
        _statu = statu;
        _isRedirect = true;
        _redirectUrl = url;

        // 并没有头部字段的设置  后面组织的时候再设置上
    }

    bool Close() const 
    {
        
        if(HasHeader("Connection") == true && GetHeader("Connection") == "keep-alive")
            return true;
        
        return false;
    }

public:
    int _statu;
    std::unordered_map<std::string, std::string> _headers;
    std::string _body;
    bool _isRedirect;
    std::string _redirectUrl;
};

typedef enum
{
    RECV_HTTP_ERR,
    RECV_HTTP_LINE,
    RECV_HTTP_HEAD,
    RECV_HTTP_BODY,
    RECV_HTTP_OVER,
}HttpRecvStatu;

#define MAX_LINE_SIZE 8192 // 一般都是 8K

class HttpContext
{
private:
    
    bool RecvHttpLine(Buffer* buf)
    {
        if(_recvStatu != RECV_HTTP_LINE) 
        {
            ERR_LOG("LINE STATUS ERROR");
            return false;
        }
        // 从哪里接收呢? 针对 Connection 接收缓冲区里面拿数据
        // 那怎么取出来呢?  Buffer 类里面 有 GetLine 成员函数
        // 1. 获取一行数据 
        std::string line = buf->GetLine();  
        // 但是还有要考虑的要素  缓冲区数据不足一行 或者  一行数据超大
        if(line.size() == 0)
        {
            // 不足一行  没找到 换行符, 
            // 判断一下缓冲区的可读数据长度 如果很长了 都不足一行, 这是有问题的
            if(buf->ReadAbleSize() > MAX_LINE_SIZE)
            {
                _recvStatu = RECV_HTTP_ERR;
                _respStatu = 414; // URL TOO LONG
                return false;
            }
            // 如果也不多 , 就等等新数据到来
            return true;
        }

        if(buf->ReadAbleSize() > MAX_LINE_SIZE)
        {
            _recvStatu = RECV_HTTP_ERR;
            _respStatu = 414;
            return false;
        }

        bool ret = ParseHttpLine(line);
        if(!ret) return false;

        // 记得略过去
        buf->MoveReadOffset(line.size());
        _recvStatu = RECV_HTTP_HEAD; // 这个也别忘
        return ret;
    }

    bool ParseHttpLine(const std::string& str)
    {
        // 解析请求行  正则表达式 直接粘过来
        // GET /index.html?user=zhangsan&password=123 HTTP/1.1\r\n
        std::smatch matches;
        std::regex e("(GET|POST|PUT|HEAD|DELETE) ([^?]*)(?:\\?(.*))? (HTTP/1\\.[01])(?:\n|\r\n)?", std::regex::icase);

        bool ret = std::regex_match(str, matches ,e);
        if(ret == false) 
        {
            _recvStatu = RECV_HTTP_ERR;
            _respStatu = 400;
            return false;
        }
        // 看看解析里面的数据 都在什么位置 然后给 http request 赋值

        _request._method = matches[1];
        std::transform(_request._method.begin(), _request._method.end(), _request._method.begin(), ::toupper);
        _request._path = matches[2];
        Util::UrlDecode(_request._path, false);

        _request._version = matches[4];
        // 查询字符串还是要单独解析的 
        std::vector<std::string> queryStrArray;
        std::string queryStr = matches[3];
        // 先看 &, 再看 =
        // 如果没有等号 格式有问题 
        Util::Split(queryStr, "&", &queryStrArray);
        for(auto& str: queryStrArray)
        {
            int pos = str.find("=");
            if(pos == std::string::npos)
            {
                _recvStatu = RECV_HTTP_ERR;
                _respStatu = 400;
                return false;
            }

            _request.SetParam(Util::UrlDecode(str.substr(0, pos), true)
            , Util::UrlDecode(str.substr(pos + 1), true));
        }
        // 但是 都完了吗?
        // 没有 首先资源路径  和  查询字符串里面都有特殊字符 所以 这里就需要进行解码
        // W3c 里面查询字符串 " " 转 "+"   资源路径没有这个

        return true;
    }


    bool RecvHttpHead(Buffer* buf)
    {
        if(_recvStatu != RECV_HTTP_HEAD) 
        {
            ERR_LOG("HEAD STATUS ERROR");
            return false;
        }
        
        // 一行一行取出数据 知道遇到空行为止
        // 头部的格式是 key: val\r\n
        
        while(1)
        {
            std::string line = buf->GetLine();
            // 但是还有要考虑的要素  缓冲区数据不足一行 或者  一行数据超大
            if(line.size() == 0)
            {
                // 不足一行  没找到 换行符, 
                // 判断一下缓冲区的可读数据长度 如果很长了 都不足一行, 这是有问题的
                if(buf->ReadAbleSize() > MAX_LINE_SIZE)
                {
                    _recvStatu = RECV_HTTP_ERR;
                    _respStatu = 414; // URL TOO LONG
                    return false;
                }
                // 如果也不多 , 就等等新数据到来
                return true;
            }

            if(buf->ReadAbleSize() > MAX_LINE_SIZE)
            {
                _recvStatu = RECV_HTTP_ERR;
                _respStatu = 414;
                return false;
            }

            if(line == "\r\n" || line == "\n") 
            {
                buf->MoveReadOffset(line.size());
                break;
            }
            
            size_t lineSzie = line.size();
            bool ret = ParseHttpHead(line);
            if(!ret) return false;

            // 记得略过去
            buf->MoveReadOffset(lineSzie);
            
        }
        // 粘的上边的
        // 但是注意头部是一行接着一行
        _recvStatu = RECV_HTTP_BODY;
        return true;
    }

    bool ParseHttpHead(std::string& line)
    {
        if(line.back() == '\n') line.pop_back();
        if(line.back() == '\r') line.pop_back();
        
        int pos = line.find(": ");
        if(pos == std::string::npos)
            {
                _recvStatu = RECV_HTTP_ERR;
                _respStatu = 400;
                return false;
            }

        _request.SetHeader(line.substr(0, pos)
        , line.substr(pos + 2));
        
        
        return true;
    }

    bool RecvHttpBody(Buffer* buf)
    {
        if(_recvStatu != RECV_HTTP_BODY) 
        {
            ERR_LOG("BODY STATUS ERROR");
            return false;
        }

        // 1.第一件事情 获取正文长度
        int bodyLen = _request.ContentLenth();
        // 如果没有正文 则请求接收完毕 
        if(bodyLen == 0) 
        {
            _recvStatu = RECV_HTTP_OVER;
            _respStatu = 200;
            return true;
        }
        // 2.当前已经接收了多少正文 取决于 Request._body , size 就是正文长度
        int curLen = _request._body.size();
        // 实际还需要接收的正文长度
        int realLen = bodyLen - curLen;
        // 3.但是也要考虑 当前缓冲区中的数据 是否是全部正文  粘包
        //  3.1 缓冲区中的数据 包含了当前请求的所有正文 则取出所需的数据
        if(buf->ReadAbleSize() >= realLen)
        {
            _request._body.append(buf->ReadPosition(), realLen);
            buf->MoveReadOffset(realLen);

            _recvStatu = RECV_HTTP_OVER;
            _respStatu = 200;
            return true;
        }
        
        //  3.2 缓冲区中数据 无法满足当前正文的需要 数据不足 取出数据 然后等待新数据到来
        _request._body.append(buf->ReadPosition(), buf->ReadAbleSize());
        buf->MoveReadOffset(buf->ReadAbleSize());
        _respStatu = 200;
        return false;
        // string 里面有个 append 接口 是专门用来追加的
    }

public:
    HttpContext():  // 标记好状态
    _recvStatu(RECV_HTTP_LINE)
    ,_respStatu(200)
    {}

    int RespStatu()
    {
        return _respStatu;
    }

    HttpRecvStatu RecvStatu()
    {
        return _recvStatu;
    }

    HttpRequest& Request()
    {
        return _request;
    }

    void RecvHttpRequest(Buffer *buf) // 接收并解析 http 请求  -> 功能细分
    {
        // 根据阶段来判断调用哪个接口
        // 按顺序来不用 break
        // 但是如果一般上 返回 false 怎么办? 状态没有设置过来 
        switch(_recvStatu)
        {
        case RECV_HTTP_LINE:
            RecvHttpLine(buf);
        case RECV_HTTP_HEAD:
            RecvHttpHead(buf);
        case RECV_HTTP_BODY:
            RecvHttpBody(buf);
        }
        
        return;
    }

    void Reset()
    {
        _respStatu = 200;
        _recvStatu = RECV_HTTP_LINE;
        _request.Reset();
    }

    bool Close()
    {
        return _request._headers["Connection"] == "keep-alive";
    }

private:
    int _respStatu; //  响应状态码
    HttpRecvStatu _recvStatu;
    HttpRequest _request;
};

class HttpServer
{
private:
    using Handler = std::function<void(const HttpRequest& , HttpResponse*)>;// 一个输入参数一个输出参数
    using HandlerList = std::vector<std::pair<std::regex, Handler>>;


private:    
    // 真正实现功能的  公有是提供给用户的
    void OnConnected(const PtrConnection& conn)
    {
        conn->SetContest(HttpContext());
        DBG_LOG("NEW CONNECTION %ld", conn->GetId());
    }

    void OnClosed(const PtrConnection& conn)
    {
        DBG_LOG("CLOSED CONNECTION %ld", conn->GetId());
    }
    
    void ErrorHandler(const HttpRequest& req, HttpResponse* resp)
    {
        // 组织一个错误展示页面
        std::string body;
        body += "<html>";
        body += "<head>";
        body += "meta http-equiv='Content-Type' content='text/html;charset=utf-8'";
        body += "</head>"; // 结束标签 
        body += "<body>"; // 正文
        body += "<h1>" ;  // 
        body += std::to_string(resp->_statu);
        body += "\r\n";
        body += Util::StatuDesc(resp->_statu);
        body += "</h1>";  // 加大加粗
        body += "</body>";
        body += "</html>";
        // 把页面数据 当做响应正文 放到 rsp 中
        
        resp->SetContent(body, "text/.html");
    }

    void OnMessage(const PtrConnection& conn, Buffer* buf) // 最主要流程都在这里面 缓冲区解析 + 数据处理
    {
       while(buf->ReadAbleSize() > 0)
       {
            // 1. 获取上下文
            HttpContext *context = conn->GetContest()->Get<HttpContext>();
            // 2. 通过上下文解析 得到 HttpRquest 对象
            //   1. 如果缓冲区数据 解析出错 就直接回复出错响应
            //   2. 如果解析正常, 且请求已经获取完毕 才开始进行处理
            context->RecvHttpRequest(buf);
            // 错误处理 写入一个错误页面
            HttpRequest &req = context->Request();
            HttpResponse resp(context->RespStatu());  // 记得状态码初始化一下 要不然 Err 里面有问题
           
            if(context->RespStatu() >= 400)
            {
                ErrorHandler(req, &resp);
                WriteResponse(conn, resp, req);
                
                context->Reset();  // 一定要重置 不然会循环调用
                buf->MoveReadOffset(buf->ReadAbleSize());
                conn->ClosedConnection();
                return ;
            }

            if(context->RecvStatu() != RECV_HTTP_OVER)
            {
                // 请求不完整 退出  等下一次调用
                return ;
            }

            // 3. 请求路由 + 业务处理
            
            
            // 4. 对 HttPResponse 进行组织发送
            Route(req, &resp);
            WriteResponse(conn, resp, req);
            // 5. 重置上下文 防止下一次处理的时候 不要收到这次的影响
            if(context->Close() == false) conn->ClosedConnection();
            
            // 5. 根据长短链接判断是否关闭或者继续处理
            context->Reset();
            // 如果不是短链接 怎么办? 这里面是个死循环
        }
    }


    void Route( HttpRequest& req, HttpResponse* resp)
    {
        // 1. 对请求进行分辨 是一个静态资源请求 还是一个功能性请求
        // GET  HEAD 都先默认是 静态资源请求
        // 先看看你 静态资源能不能成功 成功了就处理完毕了
        // 不成功 代表可能不是一个静态资源请求  Dispatcher 一下
        
        // 静态资源请求 则进行静态资源处理
        // 功能请求 就通过请求路由表 来查看是哪个功能函数 来进行处理
        // 不是静态 也没设置 对应的功能性请求处理函数 就返回 404
        if(IsFileRequest(req, resp))
        {
            return FileHandler(req, resp);
        }

        if(req._method == "GET" || req._method == "HEAD")
        {
            return Dispatcher(_getRoute, req, resp);
        }
        else if(req._method == "PUT")
        {
            return Dispatcher(_putRoute, req, resp);
        }
        else if(req._method == "POST")
        {
            return Dispatcher(_postRoute, req, resp);
        }
        else if(req._method == "DELETE")
        {
            return Dispatcher(_deleteRoute, req, resp);
        }
        //...

        resp->_statu = 405; // Method Not Allow

        // 还有一个问题 就是 如果是小写的方法怎么办? 都转成大写的  但是还有一个问题 正则匹配的时候也是大写的
        // 小写匹配大概率就会匹配失败  这个时候 我想让他即能匹配大写 也能匹配小写的
        // 正则表达式设置的时候是可以 设标志位的 icase
        // 怎么转大写? transform,  toupper
    }

    void Dispatcher(const HandlerList& handlers, HttpRequest& req, HttpResponse* resp)
    {
        // 在对应请求方法 的路由表中 查找对应请求是否含有对应资源请求的处理函数
        // 有就调用 没有就返回 404  下面是返回 405
        // 思想: 路由表中存储的键值对 -- 正则表达式 & 处理函数
        // 使用正则表达式 对请求的资源路径进行正则匹配  匹配成功就使用对应的函数进行处理
        // /numbers/(\d+) /numbers/12345
        for(auto& handler: handlers)
        {
            const std::regex &re = handler.first;   // 这里正则表达式 编译的时候很耗时所以 我们直接存 regex 对象
            const Handler &functor = handler.second;

            bool ret = std::regex_match(req._path, req._matches, re);
            if(ret == false)
            {
                continue;
            }

            return functor(req, resp);
        }

    }
    bool IsFileRequest(const HttpRequest& req, HttpResponse* resp)
    {
        // 1. 必须设置了 静态资源根目录
        if(_baseDir.empty()) return false;
        // 2. 请求方法必须是 GET 或者 HEAD
        if(req._method != "GET" && req._method != "HEAD") return false;
        // 3. 请求的资源路径必须是一个合法路径
        if(Util::VaildPath(req._path) == false) return false;
        // 4. 请求的资源必须存在  特殊如果请求的是 / ,  平时请求的话 只写.com  浏览器默认加上一个 /
        
        std::string reqPath = _baseDir + req._path;  // 避免直接修改 
        if(reqPath.back() == '/')
        {
           reqPath += "index.html";
        }

        if(Util::IsRegular(reqPath) == false)
        {
            return false;
        }
         // 如果请求 就是静态资源请求 需要加上这个 html 是特殊情况

        return true;
    }

    void WriteResponse(const PtrConnection& conn, HttpResponse& resp, const  HttpRequest& req)
    {
        //1. 完善头部字段
        if(req.Close() == false)
            resp.SetHeader("Connection", "close");
        else 
            resp.SetHeader("Connection", "keep-alive");
        // 正文长度
        if(resp._body.empty() == false && resp.HasHeader("Content-Length") == true)
        {
            resp.SetHeader("Content-Length", std::to_string(resp._body.size()));
        }
        // 正文类型
        if(resp._body.empty() == false && resp.HasHeader("Content-Type") == true)
        {
            resp.SetHeader("Content-Type", "application/octet-stream");
        }
        // 重定向
        if(resp._isRedirect)
        {
            resp.SetHeader("Location", resp._redirectUrl);
        }

        //2. 组织字符串
        std::stringstream respStr;
        respStr << req._version << " " << std::to_string(resp._statu) << " " << Util::StatuDesc(resp._statu) << "\r\n";
        for(auto& head : resp._headers)
        {
            respStr << head.first << ": " << head.second << "\r\n";
        }
        respStr << "\r\n";
        //3. 发送
        respStr << resp._body;

        conn->SendMessage(respStr.str().c_str(), respStr.str().size());
    }

    void FileHandler(const HttpRequest &req,  HttpResponse *resp)
    {
        // 把静态资源请求放到 body 里面  并设置 mime
        // 我们判断的时候 已经确定是静态资源 并且是 加上路径了
        // 其实 在这里加上也不是很合理   后续再调整吧

        // 后续调整来喽
        std::string reqPath = _baseDir + req._path;  // 避免直接修改 
        if(reqPath.back() == '/')
        {
           reqPath += "index.html";
        }

        bool ret = Util::ReadFile(reqPath, &resp->_body);
        if(ret == false) return ;

        // 设置mime
        std::string mime = Util::ExtMime(reqPath);
        resp->SetHeader("Content-Type", mime);

        return ;
    }

public:
    HttpServer(uint16_t port, uint32_t timeout = 10)// 监听服务器至少要传入一个 端口 是用来初始化 sever的
    : _server(port)
    {
        _server.EnableInactiveRelease(timeout);
        _server.SetConnectedCallBack(std::bind(&HttpServer::OnConnected, this ,std::placeholders::_1));
        _server.SetClosedCallBack(std::bind(&HttpServer::OnClosed, this, std::placeholders::_1));
        _server.SetMessageCallBack(std::bind(&HttpServer::OnMessage, this ,std::placeholders::_1, std::placeholders::_2));
    } 
    
    void SetBaseDir(const std::string& dir)
    {
        assert(Util::IsDirectory(dir));
        _baseDir = dir;
    }
    void Get(const std::string& pattern, const Handler &handler)
    {
        _getRoute.push_back(std::make_pair(std::regex(pattern), handler));  // 注意是请求(正则表达式)
    }

    void Put(const std::string& pattern, const Handler &handler)
    {
        _putRoute.push_back(std::make_pair(std::regex(pattern), handler));
    }
    void Post(const std::string& pattern, const Handler &handler)
    {
        _postRoute.push_back(std::make_pair(std::regex(pattern), handler));
    }
    void Delete(const std::string& pattern, const Handler &handler)
    {
        _deleteRoute.push_back(std::make_pair(std::regex(pattern), handler));
    }
    void SetThreadConut(int count)
    {
        _server.SetThreadCount(count);
    }
    void Listen()
    {
        _server.Start();
    }
    //void EnableInactiveRelease() // 融合进构造里面 因为 HttpServer 默认就应该有这个功能

    // 方法映射表 一个方法一个表  <string, function>
    // 根据请求直接调   但是有一种 /number/1234 -- Number()
    // 数字是不一样的  我们要怎么处理, 所以 这里的 string 不是资源路径 而是正则表达式 /number/\d+
private:
    
    HandlerList _getRoute;
    HandlerList _postRoute;
    HandlerList _deleteRoute;
    HandlerList _putRoute;

    std::string _baseDir;
    TcpServer _server;

};