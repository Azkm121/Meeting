#include "media_server.h"

#include <chrono>
#include <cstring>
#include <iostream>
#include <sstream>
#include <thread>
#ifdef _WIN32
#error "This server target is intended for Linux/POSIX sockets."
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#endif

namespace {
const long long kPeerTimeoutMs = 30000;
const long long kCleanupIntervalMs = 5000;

std::string extractJsonString(const std::string &json, const std::string &key)
{
    const std::string quotedKey = "\"" + key + "\"";
    size_t pos = json.find(quotedKey);
    if (pos == std::string::npos) {
        return "";
    }
    pos = json.find(':', pos + quotedKey.size());
    if (pos == std::string::npos) {
        return "";
    }
    ++pos;
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t')) {
        ++pos;
    }
    if (pos < json.size() && json[pos] == '"') {
        ++pos;
        const size_t end = json.find('"', pos);
        return end == std::string::npos ? "" : json.substr(pos, end - pos);
    }
    const size_t end = json.find_first_of(",}", pos);
    return end == std::string::npos ? json.substr(pos) : json.substr(pos, end - pos);
}
}

MediaServer::MediaServer(int port) : m_port(port), m_running(false)
{
}

bool MediaServer::start()
{
    int fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        std::cerr << "failed to create media socket\n";
        return false;
    }

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(static_cast<uint16_t>(m_port));

    if (::bind(fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) < 0) {
        std::cerr << "failed to bind media port " << m_port << "\n";
        ::close(fd);
        return false;
    }
    timeval readTimeout;
    readTimeout.tv_sec = 1;
    readTimeout.tv_usec = 0;
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &readTimeout, sizeof(readTimeout));
    m_running = true;
    std::thread(&MediaServer::loop, this, fd).detach();
    std::cout << "UDP media listening on " << m_port << "\n";
    return true;
}

void MediaServer::stop()
{
    m_running = false;
}

void MediaServer::loop(int fd)
{
    char buffer[4096];
    long long lastCleanupMs = nowMs();
    while (m_running) {
        const long long loopMs = nowMs();
        if (loopMs - lastCleanupMs >= kCleanupIntervalMs) {
            cleanupExpiredPeers(loopMs);
            lastCleanupMs = loopMs;
        }

        sockaddr_in peer;
        std::memset(&peer, 0, sizeof(peer));
        socklen_t len = sizeof(peer);
        int n = ::recvfrom(fd, buffer, sizeof(buffer), 0, reinterpret_cast<sockaddr *>(&peer), &len);
        if (n <= 0) {
            continue;
        }

        const std::string packet(buffer, buffer + n);
        const std::string meetingId = extractJsonString(packet, "meeting_id");
        if (meetingId.empty()) {
            continue;
        }

        const std::string userId = extractJsonString(packet, "user_id");
        const std::string streamType = extractJsonString(packet, "stream_type");
        const std::string ssrc = extractJsonString(packet, "ssrc");
        rememberPeer(meetingId, userId, streamType, ssrc, peer);
        const int forwarded = forwardToMeetingPeers(fd, meetingId, peer, buffer, n);

        if (packet.find("\"type\":\"media_state\"") != std::string::npos) {
            std::cout << "[media] meeting=" << meetingId
                      << " user=" << userId
                      << " peer=" << peerKey(peer)
                      << " stream=" << streamType
                      << " forwarded=" << forwarded
                      << " packet=" << packet << std::endl;
        }
    }
    ::close(fd);
}

std::string MediaServer::peerKey(const sockaddr_in &peer) const
{
    char ip[INET_ADDRSTRLEN] = {0};
    inet_ntop(AF_INET, &peer.sin_addr, ip, sizeof(ip));
    std::ostringstream oss;
    oss << ip << ":" << ntohs(peer.sin_port);
    return oss.str();
}

long long MediaServer::nowMs() const
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

void MediaServer::rememberPeer(const std::string &meetingId,
                               const std::string &userId,
                               const std::string &streamType,
                               const std::string &ssrc,
                               const sockaddr_in &peer)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    MediaPeer record;
    record.address = peer;
    record.userId = userId;
    record.streamType = streamType.empty() ? "unknown" : streamType;
    record.ssrc = ssrc;
    record.lastSeenMs = nowMs();
    m_meetingPeers[meetingId][peerKey(peer)] = record;
}

void MediaServer::cleanupExpiredPeers(long long now)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<std::string> emptyMeetings;
    for (std::map<std::string, std::map<std::string, MediaPeer> >::iterator meetingIt = m_meetingPeers.begin();
         meetingIt != m_meetingPeers.end();
         ++meetingIt) {
        std::vector<std::string> expiredPeers;
        for (std::map<std::string, MediaPeer>::const_iterator peerIt = meetingIt->second.begin();
             peerIt != meetingIt->second.end();
             ++peerIt) {
            if (now - peerIt->second.lastSeenMs > kPeerTimeoutMs) {
                expiredPeers.push_back(peerIt->first);
            }
        }
        for (size_t i = 0; i < expiredPeers.size(); ++i) {
            std::cout << "[media] remove expired peer meeting=" << meetingIt->first
                      << " peer=" << expiredPeers[i] << std::endl;
            meetingIt->second.erase(expiredPeers[i]);
        }
        if (meetingIt->second.empty()) {
            emptyMeetings.push_back(meetingIt->first);
        }
    }
    for (size_t i = 0; i < emptyMeetings.size(); ++i) {
        m_meetingPeers.erase(emptyMeetings[i]);
    }
}

int MediaServer::forwardToMeetingPeers(int fd,
                                       const std::string &meetingId,
                                       const sockaddr_in &sender,
                                       const char *data,
                                       int size)
{
    std::vector<sockaddr_in> peers;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        std::map<std::string, std::map<std::string, MediaPeer> >::const_iterator it = m_meetingPeers.find(meetingId);
        if (it == m_meetingPeers.end()) {
            return 0;
        }
        const std::string senderKey = peerKey(sender);
        for (std::map<std::string, MediaPeer>::const_iterator peerIt = it->second.begin(); peerIt != it->second.end(); ++peerIt) {
            if (peerIt->first != senderKey) {
                peers.push_back(peerIt->second.address);
            }
        }
    }

    int sent = 0;
    for (size_t i = 0; i < peers.size(); ++i) {
        const int result = ::sendto(fd,
                                    data,
                                    static_cast<size_t>(size),
                                    0,
                                    reinterpret_cast<const sockaddr *>(&peers[i]),
                                    sizeof(peers[i]));
        if (result >= 0) {
            ++sent;
        }
    }
    return sent;
}
