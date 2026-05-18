#ifndef MEMBER_MODULE_H
#define MEMBER_MODULE_H

#include "in_memory_database.h"
#include "router.h"

class MemberModule
{
public:
    explicit MemberModule(InMemoryDatabase *db);
    void registerRoutes(Router *router);

private:
    HttpResponse listMembers(long long meetingId);
    HttpResponse muteMember(const HttpRequest &request, long long meetingId, long long userId);
    HttpResponse muteAll(const HttpRequest &request, long long meetingId);
    HttpResponse kickMember(long long meetingId, long long userId);
    HttpResponse transferHost(long long meetingId, long long targetUserId);

private:
    InMemoryDatabase *m_db;
};

#endif
