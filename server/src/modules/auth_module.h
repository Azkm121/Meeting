#ifndef AUTH_MODULE_H
#define AUTH_MODULE_H

#include "in_memory_database.h"
#include "password_hasher.h"
#include "router.h"
#include "token_manager.h"

class AuthModule
{
public:
    AuthModule(InMemoryDatabase *db, PasswordHasher *hasher, TokenManager *tokens);
    void registerRoutes(Router *router);
    void setAllowDuplicateLogin(bool allowed);

private:
    HttpResponse registerUser(const HttpRequest &request);
    HttpResponse login(const HttpRequest &request);
    HttpResponse logout(const HttpRequest &request);
    HttpResponse refreshToken(const HttpRequest &request);

private:
    InMemoryDatabase *m_db;
    PasswordHasher *m_hasher;
    TokenManager *m_tokens;
    bool m_allowDuplicateLogin;
};

#endif
