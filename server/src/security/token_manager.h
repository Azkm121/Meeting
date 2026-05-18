#ifndef TOKEN_MANAGER_H
#define TOKEN_MANAGER_H

#include <map>
#include <mutex>
#include <string>

class TokenManager
{
public:
    std::string issueAccessToken(long long userId);
    std::string issueRefreshToken(long long userId);
    bool verifyAccessToken(const std::string &token, long long *userId) const;
    void revoke(const std::string &token);

private:
    std::string issueToken(const std::string &prefix, long long userId);

private:
    mutable std::mutex m_mutex;
    std::map<std::string, long long> m_tokens;
};

#endif
