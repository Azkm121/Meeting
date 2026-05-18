#ifndef SIGNALING_SERVER_H
#define SIGNALING_SERVER_H

#include <atomic>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include "token_manager.h"

class SignalingServer
{
public:
    SignalingServer(int port, TokenManager *tokenManager);
    bool start();
    void stop();

private:
    void acceptLoop(int serverFd);
    void handleClient(int clientFd);
    void joinRoom(int clientFd, long long meetingId);
    void leaveRoom(int clientFd);
    void broadcastToRoom(long long meetingId, const std::string &message, int exceptFd = -1);
    void removeClient(int clientFd);
    long long extractMeetingId(const std::string &line) const;
    std::string extractType(const std::string &line) const;
    std::string makeEvent(const std::string &type, const std::string &body) const;

private:
    int m_port;
    TokenManager *m_tokenManager;
    std::atomic<bool> m_running;
    std::mutex m_mutex;
    std::map<long long, std::set<int> > m_roomClients;
    std::map<int, long long> m_clientRooms;
};

#endif
