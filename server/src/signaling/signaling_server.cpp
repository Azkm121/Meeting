#include "signaling_server.h"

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
#include <unistd.h>
#endif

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
    std::string buffer;
    char chunk[2048];
    while (true) {
        int n = ::recv(clientFd, chunk, sizeof(chunk), 0);
        if (n <= 0) {
            break;
        }
        buffer.append(chunk, n);
        size_t pos = buffer.find('\n');
        while (pos != std::string::npos) {
            std::string line = buffer.substr(0, pos);
            buffer.erase(0, pos + 1);
            const std::string type = extractType(line);
            const long long meetingId = extractMeetingId(line);
            std::cout << "signaling fd=" << clientFd << " type=" << type << " meeting=" << meetingId << "\n";

            if (type == "JOIN_SIGNALING_REQ" && meetingId > 0) {
                joinRoom(clientFd, meetingId);
                const std::string ack = makeEvent("JOIN_SIGNALING_ACK", "{\"meeting_id\":" + std::to_string(meetingId) + "}");
                ::send(clientFd, ack.data(), ack.size(), 0);
                broadcastToRoom(meetingId, makeEvent("MEMBER_JOINED_PUSH", "{\"meeting_id\":" + std::to_string(meetingId) + "}"), clientFd);
            } else if (type == "LEAVE_SIGNALING_REQ") {
                long long room = meetingId;
                if (room <= 0) {
                    std::lock_guard<std::mutex> lock(m_mutex);
                    std::map<int, long long>::const_iterator it = m_clientRooms.find(clientFd);
                    room = it == m_clientRooms.end() ? 0 : it->second;
                }
                leaveRoom(clientFd);
                if (room > 0) {
                    broadcastToRoom(room, makeEvent("MEMBER_LEFT_PUSH", "{\"meeting_id\":" + std::to_string(room) + "}"), clientFd);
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
                ::send(clientFd, ack.data(), ack.size(), 0);
            }
            pos = buffer.find('\n');
        }
    }
    removeClient(clientFd);
    ::close(clientFd);
}

void SignalingServer::joinRoom(int clientFd, long long meetingId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::map<int, long long>::iterator oldRoom = m_clientRooms.find(clientFd);
    if (oldRoom != m_clientRooms.end()) {
        m_roomClients[oldRoom->second].erase(clientFd);
    }
    m_clientRooms[clientFd] = meetingId;
    m_roomClients[meetingId].insert(clientFd);
}

void SignalingServer::leaveRoom(int clientFd)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::map<int, long long>::iterator it = m_clientRooms.find(clientFd);
    if (it == m_clientRooms.end()) {
        return;
    }
    m_roomClients[it->second].erase(clientFd);
    m_clientRooms.erase(it);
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
        ::send(clients[i], message.data(), message.size(), 0);
    }
}

void SignalingServer::removeClient(int clientFd)
{
    leaveRoom(clientFd);
}

long long SignalingServer::extractMeetingId(const std::string &line) const
{
    const std::string key = "\"meeting_id\":";
    size_t pos = line.find(key);
    if (pos == std::string::npos) {
        return 0;
    }
    pos += key.size();
    while (pos < line.size() && (line[pos] == ' ' || line[pos] == '\"')) {
        ++pos;
    }
    std::string number;
    while (pos < line.size() && line[pos] >= '0' && line[pos] <= '9') {
        number += line[pos++];
    }
    return number.empty() ? 0 : std::atoll(number.c_str());
}

std::string SignalingServer::extractType(const std::string &line) const
{
    const std::string key = "\"type\":\"";
    size_t pos = line.find(key);
    if (pos == std::string::npos) {
        return "";
    }
    pos += key.size();
    const size_t end = line.find('"', pos);
    return end == std::string::npos ? "" : line.substr(pos, end - pos);
}

std::string SignalingServer::makeEvent(const std::string &type, const std::string &body) const
{
    return "{\"type\":\"" + type + "\",\"seq\":\"0\",\"timestamp\":0,\"body\":" + body + "}\n";
}

