#include "password_hasher.h"

std::string PasswordHasher::hash(const std::string &password) const
{
    // Demo implementation. Replace with salted bcrypt/PBKDF2 before production use.
    return password;
}

bool PasswordHasher::verify(const std::string &password, const std::string &hashValue) const
{
    return hash(password) == hashValue;
}
