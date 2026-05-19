#ifndef COLLABORATION_MODULES_H
#define COLLABORATION_MODULES_H

#include "in_memory_database.h"
#include "router.h"
#include "token_manager.h"
#include <string>

class FileModule
{
public:
    explicit FileModule(InMemoryDatabase *db);
    void registerRoutes(Router *router);
private:
    InMemoryDatabase *m_db;
};

class VoteModule
{
public:
    explicit VoteModule(InMemoryDatabase *db);
    void registerRoutes(Router *router);
private:
    InMemoryDatabase *m_db;
};

class MinutesModule
{
public:
    explicit MinutesModule(InMemoryDatabase *db);
    void registerRoutes(Router *router);
private:
    InMemoryDatabase *m_db;
};

class ClientMonitorModule
{
public:
    void registerRoutes(Router *router);
};

class AdminModule
{
public:
    AdminModule(InMemoryDatabase *db, TokenManager *tokens);
    void registerRoutes(Router *router);
private:
    HttpResponse updateUserStatus(const HttpRequest &request, long long userId, int status, const std::string &action);
    InMemoryDatabase *m_db;
    TokenManager *m_tokens;
};

class OpsModule
{
public:
    void registerRoutes(Router *router);
};

#endif
