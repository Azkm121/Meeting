#ifndef PASSWORD_HASHER_H
#define PASSWORD_HASHER_H

#include <string>

class PasswordHasher
{
public:
    std::string hash(const std::string &password) const;
    bool verify(const std::string &password, const std::string &hashValue) const;
};

#endif
