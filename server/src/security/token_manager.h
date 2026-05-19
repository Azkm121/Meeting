#ifndef TOKEN_MANAGER_H
#define TOKEN_MANAGER_H

#include <ctime>
#include <map>
#include <mutex>
#include <set>
#include <string>

#ifdef USE_REDIS
struct redisContext;
#endif

class TokenManager
{
public:
    TokenManager();
    ~TokenManager();

    void setTokenTtlSeconds(int seconds);
#ifdef USE_REDIS
    bool connectRedis(const std::string &host, int port, const std::string &password, int db);
#endif

    std::string issueAccessToken(long long userId);
    std::string issueRefreshToken(long long userId);
    bool verifyAccessToken(const std::string &token, long long *userId) const;
    void revoke(const std::string &token);
    void revokeUserTokens(long long userId);
    void markOnline(long long userId);
    void markOffline(long long userId);
    bool isOnline(long long userId) const;
    std::set<long long> onlineUserIds() const;

private:
    struct TokenRecord
    {
        long long userId;
        std::time_t expiresAt;
    };

    std::string issueToken(const std::string &prefix, long long userId, bool refreshToken);
    bool verifyToken(const std::string &token, long long *userId) const;
    void cleanupExpiredTokens();

private:
    mutable std::mutex m_mutex;
    std::map<std::string, TokenRecord> m_tokens;
    std::set<long long> m_onlineUsers;
    int m_tokenTtlSeconds;
#ifdef USE_REDIS
    redisContext *m_redis;
    bool m_redisEnabled;
#endif
};

#endif
