#include "http.hpp"

#define WWWROOT "./wwwroot/"

// 回显一下内容就行 没啥别的其他信息
std::string RequestStr(const HttpRequest& req)
{
    std::stringstream ss;
    ss << req._method << " " << req._path << " " << req._version << "\r\n";
    
    for(auto& it : req._params)
    {
        ss << it.first << ": " << it.second << "\r\n";
    }

    for(auto& it : req._headers)
    {
        ss << it.first << ": " << it.second << "\r\n";
    }
    ss << "\r\n";

    ss << req._body;

    return ss.str();
}


void Hello(const HttpRequest&req, HttpResponse *resp)
{
    resp->SetContent(RequestStr(req), "text/plain");
} 

void Login(const HttpRequest&req, HttpResponse *resp)
{
    resp->SetContent(RequestStr(req), "text/plain");
} 
void Put(const HttpRequest&req, HttpResponse *resp)
{
    resp->SetContent(RequestStr(req), "text/plain");
} 
void Post(const HttpRequest&req, HttpResponse *resp)
{
    resp->SetContent(RequestStr(req), "text/plain");
} 
void Delete(const HttpRequest&req, HttpResponse *resp)
{
    resp->SetContent(RequestStr(req), "text/plain");
} 


int main()
{
    HttpServer server(8080);
    server.SetThreadConut(3);
    server.SetBaseDir(WWWROOT);
    server.Get("/hello", Hello);
    server.Post("/login", Login);
    server.Put("/1234.txt", Put);
    server.Delete("/1234.txt", Delete);
    server.Listen();


    return 0;
}