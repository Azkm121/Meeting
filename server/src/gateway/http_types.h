#ifndef HTTP_TYPES_H
#define HTTP_TYPES_H

#include <map>
#include <string>

struct HttpRequest
{
    std::string method;
    std::string path;
    std::string query;
    std::map<std::string, std::string> headers;
    std::string body;
    long long userId;
    std::string token;

    HttpRequest() : userId(0) {}
};

struct HttpResponse
{
    int status;
    std::string contentType;
    std::map<std::string, std::string> headers;
    std::string body;

    HttpResponse() : status(200), contentType("application/json; charset=utf-8") {}
};

#endif
