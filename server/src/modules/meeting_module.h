#ifndef MEETING_MODULE_H
#define MEETING_MODULE_H

#include "in_memory_database.h"
#include "password_hasher.h"
#include "router.h"

class MeetingModule
{
public:
    MeetingModule(InMemoryDatabase *db, PasswordHasher *hasher);
    void registerRoutes(Router *router);

private:
    HttpResponse createMeeting(const HttpRequest &request);
    HttpResponse listMeetings(const HttpRequest &request);
    HttpResponse joinMeeting(const HttpRequest &request);
    HttpResponse getMeeting(const HttpRequest &request, long long meetingId);
    HttpResponse leaveMeeting(const HttpRequest &request, long long meetingId);
    HttpResponse endMeeting(const HttpRequest &request, long long meetingId);
    HttpResponse lockMeeting(const HttpRequest &request, long long meetingId);

private:
    InMemoryDatabase *m_db;
    PasswordHasher *m_hasher;
};

#endif
