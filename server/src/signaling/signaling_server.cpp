#include "signaling_server.h"

#include <cerrno>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#ifdef _WIN32
#error "This server target is intended for Linux/POSIX sockets."
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#endif

namespace {
const size_t kMaxSignalingLineBytes = 64 * 1024;
const int kClientReadTimeoutSeconds = 60;

std::string numberBody(long long meetingId, long long userId)
{
    std::ostringstream oss;
    oss << "{\"meeting_id\":" << meetingId << ",\"user_id\":" << userId << "}";
    return oss.str();
}
}

SignalingServer::SignalingServer(int port, TokenManager *tokenManager)
    : m_port(port), m_tokenManager(tokenManager), m_running(false)
{
}

bool SignalingServer::start()
{
    int serverFd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (serverFd < 0) {
        std::cerr << "failed to create signaling socket\n";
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
        std::cerr << "failed to bind signaling port " << m_port << "\n";
        ::close(serverFd);
        return false;
    }
    if (::listen(serverFd, 64) < 0) {
        std::cerr << "failed to listen signaling port " << m_port << "\n";
        ::close(serverFd);
        return false;
    }
    m_running = true;
    std::thread(&SignalingServer::acceptLoop, this, serverFd).detach();
    std::cout << "TCP signaling listening on " << m_port << "\n";
    return true;
}

void SignalingServer::stop()
{
    m_running = false;
}

void SignalingServer::acceptLoop(int serverFd)
{
    while (m_running) {
        int clientFd = ::accept(serverFd, 0, 0);
        if (clientFd < 0) {
            continue;
        }
        std::thread(&SignalingServer::handleClient, this, clientFd).detach();
    }
    ::close(serverFd);
}

void SignalingServer::handleClient(int clientFd)
{
    timeval timeout;
    timeout.tv_sec = kClientReadTimeoutSeconds;
    timeout.tv_usec = 0;
    setsockopt(clientFd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

    std::string buffer;
    char chunk[2048];
    bool closeConnection = false;
    while (!closeConnection) {
        int n = ::recv(clientFd, chunk, sizeof(chunk), 0);
        if (n <= 0) {
            if (n < 0 && errno == EINTR) {
                continue;
            }
            break;
        }
        buffer.append(chunk, n);
        if (buffer.size() > kMaxSignalingLineBytes) {
            sendAll(clientFd, makeErrorEvent("signaling message too large"));
            closeConnection = true;
            break;
        }
        size_t pos = buffer.find('\n');
        while (pos != std::string::npos && !closeConnection) {
            std::string line = buffer.substr(0, pos);
            buffer.erase(0, pos + 1);
            if (line.size() > kMaxSignalingLineBytes) {
                sendAll(clientFd, makeErrorEvent("signaling message too large"));
                closeConnection = true;
                break;
            }
            const std::string type = extractType(line);
            const long long meetingId = extractMeetingId(line);
            std::cout << "signaling fd=" << clientFd << " type=" << type << " meeting=" << meetingId << "\n";

            if (type == "JOIN_SIGNALING_REQ" && meetingId > 0) {
                long long userId = 0;
                if (!verifyToken(extractStringField(line, "token"), &userId)) {
                    sendAll(clientFd, makeErrorEvent("invalid token"));
                    closeConnection = true;
                    break;
                }
                joinRoom(clientFd, meetingId, userId);
                const std::string ack = makeEvent("JOIN_SIGNALING_ACK", numberBody(meetingId, userId));
                sendAll(clientFd, ack);
                broadcastToRoom(meetingId, makeEvent("MEMBER_JOINED_PUSH", numberBody(meetingId, userId)), clientFd);
            } else if (type == "LEAVE_SIGNALING_REQ") {
                long long room = meetingId;
                long long userId = 0;
                if (room <= 0) {
                    std::lock_guard<std::mutex> lock(m_mutex);
                    std::map<int, long long>::const_iterator it = m_clientRooms.find(clientFd);
                    room = it == m_clientRooms.end() ? 0 : it->second;
                }
                room = leaveRoom(clientFd, &userId);
                if (room > 0) {
                    broadcastToRoom(room, makeEvent("MEMBER_LEFT_PUSH", numberBody(room, userId)), clientFd);
                }
            } else if (type == "MEDIA_STATE_CHANGE_REQ" || type == "SCREEN_SHARE_STATE_REQ") {
                long long room = meetingId;
                if (room <= 0) {
                    std::lock_guard<std::mutex> lock(m_mutex);
                    std::map<int, long long>::const_iterator it = m_clientRooms.find(clientFd);
                    room = it == m_clientRooms.end() ? 0 : it->second;
                }
                if (room > 0) {
                    broadcastToRoom(room, makeEvent("MEMBER_STATE_CHANGED_PUSH", "{\"meeting_id\":" + std::to_string(room) + "}"), -1);
                }
            } else if (type == "HEARTBEAT") {
                const std::string ack = makeEvent("HEARTBEAT_ACK", "{}");
                sendAll(clientFd, ack);
            }
            pos = buffer.find('\n');
        }
    }
    removeClient(clientFd);
    ::close(clientFd);
}

void SignalingServer::joinRoom(int clientFd, long long meetingId, long long userId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::map<int, long long>::iterator oldRoom = m_clientRooms.find(clientFd);
    if (oldRoom != m_clientRooms.end()) {
        m_roomClients[oldRoom->second].erase(clientFd);
    }
    m_clientRooms[clientFd] = meetingId;
    m_clientUsers[clientFd] = userId;
    m_roomClients[meetingId].insert(clientFd);
}

long long SignalingServer::leaveRoom(int clientFd, long long *userId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::map<int, long long>::iterator it = m_clientRooms.find(clientFd);
    if (it == m_clientRooms.end()) {
        if (userId) {
            *userId = 0;
        }
        m_clientUsers.erase(clientFd);
        return 0;
    }
    const long long room = it->second;
    if (userId) {
        std::map<int, long long>::const_iterator userIt = m_clientUsers.find(clientFd);
        *userId = userIt == m_clientUsers.end() ? 0 : userIt->second;
    }
    m_roomClients[it->second].erase(clientFd);
    if (m_roomClients[it->second].empty()) {
        m_roomClients.erase(it->second);
    }
    m_clientRooms.erase(it);
    m_clientUsers.erase(clientFd);
    return room;
}

void SignalingServer::broadcastToRoom(long long meetingId, const std::string &message, int exceptFd)
{
    std::vector<int> clients;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        std::map<long long, std::set<int> >::const_iterator it = m_roomClients.find(meetingId);
        if (it == m_roomClients.end()) {
            return;
        }
        for (std::set<int>::const_iterator fd = it->second.begin(); fd != it->second.end(); ++fd) {
            if (*fd != exceptFd) {
                clients.push_back(*fd);
            }
        }
    }
    for (size_t i = 0; i < clients.size(); ++i) {
        sendAll(clients[i], message);
    }
}

void SignalingServer::removeClient(int clientFd)
{
    long long userId = 0;
    const long long room = leaveRoom(clientFd, &userId);
    if (room > 0) {
        broadcastToRoom(room, makeEvent("MEMBER_LEFT_PUSH", numberBody(room, userId)), clientFd);
    }
}

bool SignalingServer::sendAll(int fd, const std::string &message) const
{
    const char *data = message.data();
    size_t remaining = message.size();
    while (remaining > 0) {
#ifdef MSG_NOSIGNAL
        const int flags = MSG_NOSIGNAL;
#else
        const int flags = 0;
#endif
        ssize_t sent = ::send(fd, data, remaining, flags);
        if (sent > 0) {
            data += sent;
            remaining -= static_cast<size_t>(sent);
            continue;
        }
        if (sent < 0 && errno == EINTR) {
            continue;
        }
        if (sent < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            continue;
        }
        return false;
    }
    return true;
}

bool SignalingServer::verifyToken(const std::string &token, long long *userId) const
{
    if (!m_tokenManager || token.empty()) {
        return false;
    }
    return m_tokenManager->verifyAccessToken(token, userId);
}

std::string SignalingServer::extractStringField(const std::string &line, const std::string &field) const
{
    const std::string key = "\"" + field + "\"";
    size_t pos = line.find(key);
    if (pos == std::string::npos) {
        return "";
    }
    pos = line.find(':', pos + key.size());
    if (pos == std::string::npos) {
        return "";
    }
    ++pos;
    while (pos < line.size() && std::isspace(static_cast<unsigned char>(line[pos]))) {
        ++pos;
    }
    if (pos >= line.size() || line[pos] != '"') {
        return "";
    }
    ++pos;
    std::string value;
    bool escaping = false;
    while (pos < line.size()) {
        const char ch = line[pos++];
        if (escaping) {
            value += ch;
            escaping = false;
        } else if (ch == '\\') {
            escaping = true;
        } else if (ch == '"') {
            break;
        } else {
            value += ch;
        }
    }
    return value;
}

long long SignalingServer::extractMeetingId(const std::string &line) const
{
    const std::string key = "\"meeting_id\"";
    size_t pos = line.find(key);
    if (pos == std::string::npos) {
        return 0;
    }
    pos += key.size();
    while (pos < line.size() && std::isspace(static_cast<unsigned char>(line[pos]))) {
        ++pos;
    }
    if (pos >= line.size() || line[pos] != ':') {
        return 0;
    }
    ++pos;
    while (pos < line.size() && (std::isspace(static_cast<unsigned char>(line[pos])) || line[pos] == '\"')) {
        ++pos;
    }
    std::string number;
    while (pos < line.size() && line[pos] >= '0' && line[pos] <= '9') {
        number += line[pos++];
    }
    if (number.empty()) {
        return 0;
    }
    try {
        return std::stoll(number);
    } catch (...) {
        return 0;
    }
}

std::string SignalingServer::extractType(const std::string &line) const
{
    return extractStringField(line, "type");
}

std::string SignalingServer::makeEvent(const std::string &type, const std::string &body) const
{
    return "{\"type\":\"" + type + "\",\"seq\":\"0\",\"timestamp\":0,\"body\":" + body + "}\n";
}

std::string SignalingServer::makeErrorEvent(const std::string &message) const
{
    return makeEvent("ERROR", "{\"message\":\"" + message + "\"}");
}

