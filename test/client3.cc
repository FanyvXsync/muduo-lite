#include "../source/Server.hpp"

int main()
{
    Socket cliSock;
    cliSock.CreateClient(8080, "127.0.0.1");

    std::string req = "GET /hello HTTP/1.1\r\nConnection: keep-alive\r\nContent-Length: 100\r\n\r\nlcx";

    
    while(1)
    {
        assert(cliSock.Send(req.c_str(), req.size()) != -1);
        assert(cliSock.Send(req.c_str(), req.size()) != -1);
        assert(cliSock.Send(req.c_str(), req.size()) != -1);
        assert(cliSock.Send(req.c_str(), req.size()) != -1);
        assert(cliSock.Send(req.c_str(), req.size()) != -1);
        char buf[1024] = {0};
        assert(cliSock.Recv(buf, 1023));

        DBG_LOG("%s", buf);
        sleep(20);
    }
    

    cliSock.Close();

    return 0;
}