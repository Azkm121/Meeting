#include "token_manager.h"

#include <cstdlib>
#include <sstream>
#include <ctime>

std::string TokenManager::issueAccessToken(long long userId)
{
    return issueToken("access", userId);
}

std::string TokenManager::issueRefreshToken(long long userId)
{
    return issueToken("refresh", userId);
}

bool TokenManager::verifyAccessToken(const std::string &token, long long *userId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::map<std::string, long long>::const_iterator it = m_tokens.find(token);
    if (it == m_tokens.end()) {
        return false;
    }
    if (userId) {
        *userId = it->second;
    }
    return true;
}

void TokenManager::revoke(const std::string &token)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_tokens.erase(token);
}

std::string TokenManager::issueToken(const std::string &prefix, long long userId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::ostringstream oss;
    oss << prefix << "_" << userId << "_" << std::time(0) << "_" << std::rand();
    const std::string token = oss.str();
    m_tokens[token] = userId;
    return token;
}
