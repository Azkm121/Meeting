#include "token_manager.h"

#include <cstdlib>
#include <sstream>
#include <ctime>

#ifdef USE_REDIS
#include "hiredis.h"
#endif

TokenManager::TokenManager()
    : m_tokenTtlSeconds(7200)
#ifdef USE_REDIS
      , m_redis(0), m_redisEnabled(false)
#endif
{
}

TokenManager::~TokenManager()
{
#ifdef USE_REDIS
    if (m_redis) {
        redisFree(m_redis);
        m_redis = 0;
    }
#endif
}

void TokenManager::setTokenTtlSeconds(int seconds)
{
    if (seconds <= 0) {
        return;
    }
    std::lock_guard<std::mutex> lock(m_mutex);
    m_tokenTtlSeconds = seconds;
}

#ifdef USE_REDIS
bool TokenManager::connectRedis(const std::string &host, int port, const std::string &password, int db)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_redis) {
        redisFree(m_redis);
        m_redis = 0;
        m_redisEnabled = false;
    }

    m_redis = redisConnect(host.c_str(), port);
    if (!m_redis || m_redis->err) {
        return false;
    }
    if (!password.empty()) {
        redisReply *reply = static_cast<redisReply *>(redisCommand(m_redis, "AUTH %s", password.c_str()));
        if (!reply || reply->type == REDIS_REPLY_ERROR) {
            if (reply) freeReplyObject(reply);
            return false;
        }
        freeReplyObject(reply);
    }
    if (db > 0) {
        redisReply *reply = static_cast<redisReply *>(redisCommand(m_redis, "SELECT %d", db));
        if (!reply || reply->type == REDIS_REPLY_ERROR) {
            if (reply) freeReplyObject(reply);
            return false;
        }
        freeReplyObject(reply);
    }
    m_redisEnabled = true;
    return true;
}
#endif

std::string TokenManager::issueAccessToken(long long userId)
{
    return issueToken("access", userId, false);
}

std::string TokenManager::issueRefreshToken(long long userId)
{
    return issueToken("refresh", userId, true);
}

bool TokenManager::verifyAccessToken(const std::string &token, long long *userId) const
{
    return verifyToken(token, userId);
}

void TokenManager::revoke(const std::string &token)
{
    std::lock_guard<std::mutex> lock(m_mutex);
#ifdef USE_REDIS
    if (m_redisEnabled) {
        redisReply *reply = static_cast<redisReply *>(redisCommand(m_redis, "DEL meeting:token:%s", token.c_str()));
        if (reply) freeReplyObject(reply);
    }
#endif
    m_tokens.erase(token);
}

void TokenManager::revokeUserTokens(long long userId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
#ifdef USE_REDIS
    if (m_redisEnabled) {
        redisReply *reply = static_cast<redisReply *>(redisCommand(m_redis, "SREM meeting:online_users %lld", userId));
        if (reply) freeReplyObject(reply);
    }
#endif
    for (std::map<std::string, TokenRecord>::iterator it = m_tokens.begin(); it != m_tokens.end();) {
        if (it->second.userId == userId) {
            m_tokens.erase(it++);
        } else {
            ++it;
        }
    }
    m_onlineUsers.erase(userId);
}

void TokenManager::markOnline(long long userId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
#ifdef USE_REDIS
    if (m_redisEnabled) {
        redisReply *reply = static_cast<redisReply *>(redisCommand(m_redis, "SADD meeting:online_users %lld", userId));
        if (reply) freeReplyObject(reply);
    }
#endif
    m_onlineUsers.insert(userId);
}

void TokenManager::markOffline(long long userId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
#ifdef USE_REDIS
    if (m_redisEnabled) {
        redisReply *reply = static_cast<redisReply *>(redisCommand(m_redis, "SREM meeting:online_users %lld", userId));
        if (reply) freeReplyObject(reply);
    }
#endif
    m_onlineUsers.erase(userId);
}

bool TokenManager::isOnline(long long userId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
#ifdef USE_REDIS
    if (m_redisEnabled) {
        redisReply *reply = static_cast<redisReply *>(redisCommand(m_redis, "SISMEMBER meeting:online_users %lld", userId));
        const bool online = reply && reply->type == REDIS_REPLY_INTEGER && reply->integer == 1;
        if (reply) freeReplyObject(reply);
        return online;
    }
#endif
    return m_onlineUsers.find(userId) != m_onlineUsers.end();
}

std::set<long long> TokenManager::onlineUserIds() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
#ifdef USE_REDIS
    if (m_redisEnabled) {
        std::set<long long> ids;
        redisReply *reply = static_cast<redisReply *>(redisCommand(m_redis, "SMEMBERS meeting:online_users"));
        if (reply && reply->type == REDIS_REPLY_ARRAY) {
            for (size_t i = 0; i < reply->elements; ++i) {
                ids.insert(std::atoll(reply->element[i]->str));
            }
        }
        if (reply) freeReplyObject(reply);
        return ids;
    }
#endif
    return m_onlineUsers;
}

std::string TokenManager::issueToken(const std::string &prefix, long long userId, bool refreshToken)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    cleanupExpiredTokens();

    std::ostringstream oss;
    oss << prefix << "_" << userId << "_" << std::time(0) << "_" << std::rand();
    const std::string token = oss.str();
    const int ttl = refreshToken ? m_tokenTtlSeconds * 24 : m_tokenTtlSeconds;

#ifdef USE_REDIS
    if (m_redisEnabled) {
        redisReply *reply = static_cast<redisReply *>(redisCommand(m_redis,
                                                                   "SETEX meeting:token:%s %d %lld",
                                                                   token.c_str(),
                                                                   ttl,
                                                                   userId));
        if (reply) freeReplyObject(reply);
        reply = static_cast<redisReply *>(redisCommand(m_redis, "SADD meeting:online_users %lld", userId));
        if (reply) freeReplyObject(reply);
    }
#endif

    TokenRecord record;
    record.userId = userId;
    record.expiresAt = std::time(0) + ttl;
    m_tokens[token] = record;
    m_onlineUsers.insert(userId);
    return token;
}

bool TokenManager::verifyToken(const std::string &token, long long *userId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
#ifdef USE_REDIS
    if (m_redisEnabled) {
        redisReply *reply = static_cast<redisReply *>(redisCommand(m_redis, "GET meeting:token:%s", token.c_str()));
        if (!reply || reply->type == REDIS_REPLY_NIL) {
            if (reply) freeReplyObject(reply);
            return false;
        }
        if (reply->type == REDIS_REPLY_STRING) {
            if (userId) {
                *userId = std::atoll(reply->str);
            }
            freeReplyObject(reply);
            return true;
        }
        freeReplyObject(reply);
        return false;
    }
#endif
    const std::time_t now = std::time(0);
    std::map<std::string, TokenRecord>::const_iterator it = m_tokens.find(token);
    if (it == m_tokens.end() || it->second.expiresAt < now) {
        return false;
    }
    if (userId) {
        *userId = it->second.userId;
    }
    return true;
}

void TokenManager::cleanupExpiredTokens()
{
    const std::time_t now = std::time(0);
    for (std::map<std::string, TokenRecord>::iterator it = m_tokens.begin(); it != m_tokens.end();) {
        if (it->second.expiresAt < now) {
            m_tokens.erase(it++);
        } else {
            ++it;
        }
    }
}

