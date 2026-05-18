#ifndef USER_MODULE_H
#define USER_MODULE_H

#include "in_memory_database.h"
#include "password_hasher.h"
#include "router.h"

class UserModule
{
public:
    UserModule(InMemoryDatabase *db, PasswordHasher *hasher);
    void registerRoutes(Router *router);

private:
    HttpResponse getMe(const HttpRequest &request);
    HttpResponse updateMe(const HttpRequest &request);
    HttpResponse changePassword(const HttpRequest &request);

private:
    InMemoryDatabase *m_db;
    PasswordHasher *m_hasher;
};

#endif
