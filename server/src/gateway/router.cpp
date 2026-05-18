#include "router.h"

#include "api_response.h"

void Router::add(const std::string &method, const std::string &pattern, Handler handler)
{
    Route route;
    route.method = method;
    route.pattern = pattern;
    route.parts = splitPath(pattern);
    route.handler = handler;
    m_routes.push_back(route);
}

HttpResponse Router::handle(const HttpRequest &request) const
{
    for (size_t i = 0; i < m_routes.size(); ++i) {
        std::map<std::string, std::string> params;
        if (match(m_routes[i], request, &params)) {
            return m_routes[i].handler(request, params);
        }
    }

    HttpResponse response;
    response.status = 404;
    response.body = ApiResponse::error(10001, "route not found");
    return response;
}

std::vector<std::string> Router::splitPath(const std::string &path)
{
    std::vector<std::string> parts;
    size_t start = 0;
    while (start < path.size()) {
        while (start < path.size() && path[start] == '/') {
            ++start;
        }
        size_t end = start;
        while (end < path.size() && path[end] != '/') {
            ++end;
        }
        if (end > start) {
            parts.push_back(path.substr(start, end - start));
        }
        start = end;
    }
    return parts;
}

bool Router::match(const Route &route,
                   const HttpRequest &request,
                   std::map<std::string, std::string> *params)
{
    if (route.method != request.method) {
        return false;
    }
    const std::vector<std::string> requestParts = splitPath(request.path);
    if (requestParts.size() != route.parts.size()) {
        return false;
    }
    for (size_t i = 0; i < route.parts.size(); ++i) {
        const std::string &pattern = route.parts[i];
        if (!pattern.empty() && pattern[0] == '{' && pattern[pattern.size() - 1] == '}') {
            (*params)[pattern.substr(1, pattern.size() - 2)] = requestParts[i];
        } else if (pattern != requestParts[i]) {
            return false;
        }
    }
    return true;
}
