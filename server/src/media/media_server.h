#ifndef MEDIA_SERVER_H
#define MEDIA_SERVER_H

#include <atomic>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include <netinet/in.h>

class MediaServer
{
public:
    explicit MediaServer(int port);
    bool start();
    void stop();

private:
    struct MediaPeer
    {
        sockaddr_in address;
        std::string userId;
        std::string streamType;
        std::string ssrc;
        long long lastSeenMs;
    };

    void loop(int fd);
    std::string peerKey(const sockaddr_in &peer) const;
    long long nowMs() const;
    void rememberPeer(const std::string &meetingId,
                      const std::string &userId,
                      const std::string &streamType,
                      const std::string &ssrc,
                      const sockaddr_in &peer);
    void cleanupExpiredPeers(long long now);
    int forwardToMeetingPeers(int fd,
                               const std::string &meetingId,
                               const sockaddr_in &sender,
                               const char *data,
                               int size);

private:
    int m_port;
    std::atomic<bool> m_running;
    std::mutex m_mutex;
    std::map<std::string, std::map<std::string, MediaPeer> > m_meetingPeers;
};

#endif
