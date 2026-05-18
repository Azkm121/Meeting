#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include <atomic>
#include "router.h"
#include "token_manager.h"

class HttpServer
{
public:
    HttpServer(int port, const Router &router, TokenManager *tokenManager);

    bool start();
    void stop();

private:
    void acceptLoop(int serverFd);
    void handleClient(int clientFd);
    HttpRequest parseRequest(const std::string &raw);
    std::string serializeResponse(const HttpResponse &response);
    bool shouldSkipAuth(const HttpRequest &request) const;

private:
    int m_port;
    const Router &m_router;
    TokenManager *m_tokenManager;
    std::atomic<bool> m_running;
};

#endif
