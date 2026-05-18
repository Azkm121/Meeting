#ifndef CHAT_MODULE_H
#define CHAT_MODULE_H

#include "in_memory_database.h"
#include "router.h"

class ChatModule
{
public:
    explicit ChatModule(InMemoryDatabase *db);
    void registerRoutes(Router *router);

private:
    HttpResponse listMessages(long long meetingId);
    HttpResponse sendMessage(const HttpRequest &request, long long meetingId);
    HttpResponse pinMessage(long long meetingId, long long messageId);

private:
    InMemoryDatabase *m_db;
};

#endif
