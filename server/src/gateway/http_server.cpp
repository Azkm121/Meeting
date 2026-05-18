#include "http_server.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <sstream>
#include <thread>
#ifdef _WIN32
#error "This server target is intended for Linux/POSIX sockets."
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif
#include "api_response.h"

namespace {
std::string trim(const std::string &value)
{
    const std::string whitespace = " \t\r\n";
    const size_t begin = value.find_first_not_of(whitespace);
    if (begin == std::string::npos) {
        return "";
    }
    const size_t end = value.find_last_not_of(whitespace);
    return value.substr(begin, end - begin + 1);
}

std::string toLower(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

const char *reasonPhrase(int status)
{
    switch (status) {
    case 200: return "OK";
    case 204: return "No Content";
    case 400: return "Bad Request";
    case 401: return "Unauthorized";
    case 403: return "Forbidden";
    case 404: return "Not Found";
    case 500: return "Internal Server Error";
    default: return "OK";
    }
}

bool sendAll(int fd, const std::string &bytes)
{
    size_t sent = 0;
    while (sent < bytes.size()) {
        ssize_t n = ::send(fd, bytes.data() + sent, bytes.size() - sent, 0);
        if (n <= 0) {
            return false;
        }
        sent += static_cast<size_t>(n);
    }
    return true;
}
}

HttpServer::HttpServer(int port, const Router &router, TokenManager *tokenManager)
    : m_port(port),
      m_router(router),
      m_tokenManager(tokenManager),
      m_running(false)
{
}

bool HttpServer::start()
{
    int serverFd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (serverFd < 0) {
        std::cerr << "failed to create http socket\n";
        return false;
    }

    int opt = 1;
    setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(static_cast<uint16_t>(m_port));

    if (::bind(serverFd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) < 0) {
        std::cerr << "failed to bind http port " << m_port << "\n";
        ::close(serverFd);
        return false;
    }
    if (::listen(serverFd, 64) < 0) {
        std::cerr << "failed to listen http port " << m_port << "\n";
        ::close(serverFd);
        return false;
    }

    m_running = true;
    std::thread(&HttpServer::acceptLoop, this, serverFd).detach();
    std::cout << "HTTP API listening on " << m_port << "\n";
    return true;
}

void HttpServer::stop()
{
    m_running = false;
}

void HttpServer::acceptLoop(int serverFd)
{
    while (m_running) {
        int clientFd = ::accept(serverFd, 0, 0);
        if (clientFd < 0) {
            continue;
        }
        std::thread(&HttpServer::handleClient, this, clientFd).detach();
    }
    ::close(serverFd);
}

void HttpServer::handleClient(int clientFd)
{
    std::string raw;
    char buffer[4096];
    int n = 0;
    while ((n = ::recv(clientFd, buffer, sizeof(buffer), 0)) > 0) {
        raw.append(buffer, n);
        size_t headerEnd = raw.find("\r\n\r\n");
        if (headerEnd != std::string::npos) {
            size_t contentLength = 0;
            const std::string header = raw.substr(0, headerEnd);
            std::istringstream headerStream(header);
            std::string line;
            while (std::getline(headerStream, line)) {
                if (!line.empty() && line[line.size() - 1] == '\r') {
                    line.erase(line.size() - 1);
                }
                size_t colon = line.find(':');
                if (colon == std::string::npos) {
                    continue;
                }
                if (toLower(line.substr(0, colon)) == "content-length") {
                    contentLength = static_cast<size_t>(std::atoi(trim(line.substr(colon + 1)).c_str()));
                    break;
                }
            }
            if (raw.size() >= headerEnd + 4 + contentLength) {
                break;
            }
        }
    }

    HttpRequest request = parseRequest(raw);
    HttpResponse response;

    if (request.method.empty() || request.path.empty()) {
        response.status = 400;
        response.body = ApiResponse::error(10001, "bad request");
    } else if (request.method == "OPTIONS") {
        response.status = 204;
        response.body = "";
    } else if (!shouldSkipAuth(request)) {
        std::map<std::string, std::string>::const_iterator it = request.headers.find("authorization");
        if (it == request.headers.end() || it->second.find("Bearer ") != 0) {
            response.status = 401;
            response.body = ApiResponse::error(10002, "missing token");
        } else {
            request.token = it->second.substr(7);
            if (!m_tokenManager->verifyAccessToken(request.token, &request.userId)) {
                response.status = 401;
                response.body = ApiResponse::error(10003, "invalid token");
            } else {
                response = m_router.handle(request);
            }
        }
    } else {
        response = m_router.handle(request);
    }

    const std::string bytes = serializeResponse(response);
    sendAll(clientFd, bytes);
    ::close(clientFd);
}

HttpRequest HttpServer::parseRequest(const std::string &raw)
{
    HttpRequest request;
    size_t headerEnd = raw.find("\r\n\r\n");
    std::string header = headerEnd == std::string::npos ? raw : raw.substr(0, headerEnd);
    request.body = headerEnd == std::string::npos ? "" : raw.substr(headerEnd + 4);

    std::istringstream iss(header);
    std::string line;
    if (std::getline(iss, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') {
            line.erase(line.size() - 1);
        }
        std::istringstream first(line);
        std::string target;
        first >> request.method >> target;
        size_t q = target.find('?');
        request.path = q == std::string::npos ? target : target.substr(0, q);
        request.query = q == std::string::npos ? "" : target.substr(q + 1);
        const std::string prefix = "/api/v1";
        if (request.path.find(prefix) == 0) {
            request.path = request.path.substr(prefix.size());
            if (request.path.empty()) {
                request.path = "/";
            }
        }
    }

    while (std::getline(iss, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') {
            line.erase(line.size() - 1);
        }
        size_t colon = line.find(':');
        if (colon == std::string::npos) {
            continue;
        }
        std::string key = line.substr(0, colon);
        std::string value = line.substr(colon + 1);
        request.headers[toLower(key)] = trim(value);
    }
    return request;
}

std::string HttpServer::serializeResponse(const HttpResponse &response)
{
    std::ostringstream oss;
    oss << "HTTP/1.1 " << response.status << " " << reasonPhrase(response.status) << "\r\n";
    oss << "Content-Type: " << response.contentType << "\r\n";
    oss << "Access-Control-Allow-Origin: *\r\n";
    oss << "Access-Control-Allow-Headers: Content-Type, Authorization\r\n";
    oss << "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n";
    oss << "Connection: close\r\n";
    oss << "Content-Length: " << response.body.size() << "\r\n";
    for (std::map<std::string, std::string>::const_iterator it = response.headers.begin(); it != response.headers.end(); ++it) {
        oss << it->first << ": " << it->second << "\r\n";
    }
    oss << "\r\n";
    oss << response.body;
    return oss.str();
}

bool HttpServer::shouldSkipAuth(const HttpRequest &request) const
{
    return (request.method == "POST" && request.path == "/auth/register")
        || (request.method == "POST" && request.path == "/auth/login")
        || (request.method == "GET" && request.path == "/ops/health");
}
