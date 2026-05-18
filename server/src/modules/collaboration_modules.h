#ifndef COLLABORATION_MODULES_H
#define COLLABORATION_MODULES_H

#include "in_memory_database.h"
#include "router.h"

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
    explicit AdminModule(InMemoryDatabase *db);
    void registerRoutes(Router *router);
private:
    InMemoryDatabase *m_db;
};

class OpsModule
{
public:
    void registerRoutes(Router *router);
};

#endif
