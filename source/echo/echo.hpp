#include "../Server.hpp"

class EchoServer
{
using PtrConnection = std::shared_ptr<Connection>;


public:

    EchoServer(int port) : _server(port) {
        _server.SetThreadCount(2);
        _server.EnableInactiveRelease(10);
        _server.SetClosedCallBack(std::bind(&EchoServer::OnClosed, this, std::placeholders::_1));
        _server.SetConnectedCallBack(std::bind(&EchoServer::OnConnected, this, std::placeholders::_1));
        _server.SetMessageCallBack(std::bind(&EchoServer::OnMessage, this, std::placeholders::_1, std::placeholders::_2));
    }

    void Start()
    {
        _server.Start();
    }

private:
    void OnConnected(const PtrConnection &conn) 
    {
        DBG_LOG("NEW CONNECTION:%p", conn.get());
    }

    void OnClosed(const PtrConnection &conn) 
    {
        DBG_LOG("CLOSE CONNECTION:%p", conn.get());
    }

    void OnMessage(const PtrConnection &conn, Buffer *buf) 
    {
        std::string str = buf->ReadAsString(buf->ReadAbleSize());
        buf->MoveReadOffset(str.size());
        
        conn->SendMeaage(str.c_str(), str.size());
        conn->ClosedConnection();
    }


private:
    TcpServer _server;
};