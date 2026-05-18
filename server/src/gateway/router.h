#ifndef ROUTER_H
#define ROUTER_H

#include <functional>
#include <map>
#include <string>
#include <vector>
#include "http_types.h"

typedef std::function<HttpResponse(const HttpRequest &, const std::map<std::string, std::string> &)> Handler;

class Router
{
public:
    void add(const std::string &method, const std::string &pattern, Handler handler);
    HttpResponse handle(const HttpRequest &request) const;

private:
    struct Route
    {
        std::string method;
        std::string pattern;
        std::vector<std::string> parts;
        Handler handler;
    };

    static std::vector<std::string> splitPath(const std::string &path);
    static bool match(const Route &route,
                      const HttpRequest &request,
                      std::map<std::string, std::string> *params);

private:
    std::vector<Route> m_routes;
};

#endif
