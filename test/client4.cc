// 业务处理超时 查看服务器的处理情况
// 当服务器 达到了一个性能瓶颈 在一次业务处理中国花费了太长时间（超时时间）
// 其实怎么都不为过 
// 预估结果:
// 1. 在一次 业务中耗费太长时间 导致其他链接也被连累超时
// 假设: 2345 描述符就绪 
// 1. 
#include "../source/Server.hpp"


int main()
{
    
    signal(SIGCHLD, SIG_IGN);

    for(int i = 0; i < 10 ; i++)
    {
        pid_t pid = fork();
        if(pid < 0)
        {
            DBG_LOG("FORK ERROR");
            return -1;
        }
        else if(pid == 0)
        {
            Socket cliSock;
            cliSock.CreateClient(8080, "127.0.0.1");
            std::string req = "GET /hello HTTP/1.1\r\nConnection: keep-alive\r\nContent-Length: 0\r\n\r\n";
    
            while(1)
            {
                assert(cliSock.Send(req.c_str(), req.size()) != -1);
                char buf[1024] = {0};
               
                assert(cliSock.Recv(buf, 1023));
                
                DBG_LOG("%s", buf);
                
            }
            cliSock.Close();

            exit(0);
        }

    }

    while(1)
        sleep(1);
  
    return 0;
}