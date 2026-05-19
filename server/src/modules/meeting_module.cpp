#include "meeting_module.h"

#include <cstdlib>
#include <iostream>
#include "api_response.h"
#include "json.h"
#include "serializers.h"

namespace {
std::string trim(const std::string &value)
{
    const std::string whitespace = " \t\r\n";
    const size_t begin = value.find_first_not_of(whitespace);
    if (begin == std::string::npos) {
        return "";
    }
    const size_t end = value.find_last_not_of(whitespace);
    return value.substr(begin, end - begin + 1);
}

std::string serverHostFromRequest(const HttpRequest &request)
{
    std::map<std::string, std::string>::const_iterator it = request.headers.find("host");
    if (it == request.headers.end() || it->second.empty()) {
        return "127.0.0.1";
    }
    const std::string host = it->second;
    const size_t bracketEnd = host.find(']');
    if (!host.empty() && host[0] == '[' && bracketEnd != std::string::npos) {
        return host.substr(1, bracketEnd - 1);
    }
    const size_t colon = host.find(':');
    return colon == std::string::npos ? host : host.substr(0, colon);
}
}

MeetingModule::MeetingModule(InMemoryDatabase *db, PasswordHasher *hasher)
    : m_db(db), m_hasher(hasher)
{
}

void MeetingModule::registerRoutes(Router *router)
{
    router->add("POST", "/meetings", [this](const HttpRequest &req, const std::map<std::string, std::string> &) {
        return createMeeting(req);
    });
    router->add("GET", "/meetings", [this](const HttpRequest &req, const std::map<std::string, std::string> &) {
        return listMeetings(req);
    });
    router->add("POST", "/meetings/join", [this](const HttpRequest &req, const std::map<std::string, std::string> &) {
        return joinMeeting(req);
    });
    router->add("GET", "/meetings/{meeting_id}", [this](const HttpRequest &req, const std::map<std::string, std::string> &p) {
        return getMeeting(req, std::atoll(p.at("meeting_id").c_str()));
    });
    router->add("POST", "/meetings/{meeting_id}/leave", [this](const HttpRequest &req, const std::map<std::string, std::string> &p) {
        return leaveMeeting(req, std::atoll(p.at("meeting_id").c_str()));
    });
    router->add("POST", "/meetings/{meeting_id}/end", [this](const HttpRequest &req, const std::map<std::string, std::string> &p) {
        return endMeeting(req, std::atoll(p.at("meeting_id").c_str()));
    });
    router->add("POST", "/meetings/{meeting_id}/lock", [this](const HttpRequest &req, const std::map<std::string, std::string> &p) {
        return lockMeeting(req, std::atoll(p.at("meeting_id").c_str()));
    });
}

HttpResponse MeetingModule::createMeeting(const HttpRequest &request)
{
    HttpResponse response;
    std::map<std::string, std::string> body = json::parseFlatObject(request.body);
    if (body["title"].empty()) {
        response.body = ApiResponse::error(10001, "title required");
        return response;
    }
    User user;
    m_db->findUserById(request.userId, &user);
    Meeting meeting = m_db->createMeeting(body["title"],
                                          m_hasher->hash(body["password"]),
                                          body["waiting_room_enabled"] == "true",
                                          request.userId);
    m_db->upsertMember(meeting.id, request.userId, user.nickname, "host", "online");
    m_db->addOperationLog(request.userId, "CREATE_MEETING", "meeting", meeting.id, meeting.title);
    std::cout << "[meeting] created id=" << meeting.id
              << " meeting_no=" << meeting.meetingNo
              << " host_id=" << request.userId << std::endl;
    response.body = ApiResponse::success(meetingDetailToJson(meeting, m_db->listMembers(meeting.id)));
    return response;
}

HttpResponse MeetingModule::listMeetings(const HttpRequest &request)
{
    std::vector<Meeting> meetings = m_db->listMeetings();
    std::vector<std::string> items;
    for (size_t i = 0; i < meetings.size(); ++i) {
        items.push_back(meetingSummaryToJson(meetings[i], m_db->memberCount(meetings[i].id)));
    }
    HttpResponse response;
    response.body = ApiResponse::page(json::array(items), 1, 20, static_cast<int>(items.size()));
    return response;
}

HttpResponse MeetingModule::joinMeeting(const HttpRequest &request)
{
    HttpResponse response;
    std::map<std::string, std::string> body = json::parseFlatObject(request.body);
    const std::string meetingNo = trim(body["meeting_no"]);
    std::cout << "[meeting] join request meeting_no=" << meetingNo
              << " user_id=" << request.userId << std::endl;
    Meeting meeting;
    if (!m_db->findMeetingByNo(meetingNo, &meeting)) {
        std::vector<Meeting> existingMeetings = m_db->listMeetings();
        std::cout << "[meeting] join failed, meeting not found. requested_no=" << meetingNo
                  << " existing_count=" << existingMeetings.size();
        for (size_t i = 0; i < existingMeetings.size(); ++i) {
            std::cout << " existing_no=" << existingMeetings[i].meetingNo;
        }
        std::cout << std::endl;
        response.body = ApiResponse::error(30001, "meeting not found");
        return response;
    }
    if (meeting.status == 2) {
        response.body = ApiResponse::error(30005, "meeting ended");
        return response;
    }
    if (meeting.locked) {
        response.body = ApiResponse::error(30003, "meeting locked");
        return response;
    }
    if (!meeting.passwordHash.empty() && !m_hasher->verify(body["password"], meeting.passwordHash)) {
        response.body = ApiResponse::error(30002, "bad meeting password");
        return response;
    }
    User user;
    m_db->findUserById(request.userId, &user);
    MeetingMember existing;
    bool exists = m_db->findMember(meeting.id, request.userId, &existing);
    if (exists && existing.status == "rejected") {
        response.body = ApiResponse::error(30006, "join request rejected by host");
        return response;
    }
    if (meeting.waitingRoomEnabled && request.userId != meeting.hostId) {
        if (!exists || existing.status != "online") {
            m_db->addWaitingRoomEntry(meeting.id, request.userId, user.nickname);
            MeetingMember waitingSelf;
            waitingSelf.meetingId = meeting.id;
            waitingSelf.userId = request.userId;
            waitingSelf.nickname = user.nickname;
            waitingSelf.role = "member";
            waitingSelf.status = "waiting";
            waitingSelf.audioMuted = false;
            waitingSelf.videoMuted = false;
            waitingSelf.sharingScreen = false;
            std::string waitingData = json::object({
                {"join_status", json::quote("waiting")},
                {"meeting", meetingDetailToJson(meeting, m_db->listMembers(meeting.id))},
                {"self_member", memberToJson(waitingSelf)}
            });
            response.body = ApiResponse::success(waitingData);
            return response;
        }
    }
    std::string role = request.userId == meeting.hostId ? "host" : "member";
    MeetingMember self = exists ? existing : m_db->upsertMember(meeting.id, request.userId, user.nickname, role, "online");
    self.status = "online";
    m_db->updateMember(self);

    const std::string serverHost = serverHostFromRequest(request);
    std::string signaling = json::object({
        {"protocol", json::quote("tcp")},
        {"host", json::quote(serverHost)},
        {"port", "9001"},
        {"path", json::quote("")}
    });
    std::string media = json::object({
        {"protocol", json::quote("udp")},
        {"host", json::quote(serverHost)},
        {"port", "9000"},
        {"room_token", json::quote("demo-room-token")}
    });
    std::string data = json::object({
        {"join_status", json::quote("joined")},
        {"meeting", meetingDetailToJson(meeting, m_db->listMembers(meeting.id))},
        {"self_member", memberToJson(self)},
        {"signaling_server", signaling},
        {"media_server", media}
    });
    response.body = ApiResponse::success(data);
    return response;
}

HttpResponse MeetingModule::getMeeting(const HttpRequest &request, long long meetingId)
{
    HttpResponse response;
    Meeting meeting;
    if (!m_db->findMeetingById(meetingId, &meeting)) {
        response.body = ApiResponse::error(30001, "meeting not found");
        return response;
    }
    response.body = ApiResponse::success(meetingDetailToJson(meeting, m_db->listMembers(meetingId)));
    return response;
}

HttpResponse MeetingModule::leaveMeeting(const HttpRequest &request, long long meetingId)
{
    m_db->removeMember(meetingId, request.userId);
    m_db->addOperationLog(request.userId, "LEAVE_MEETING", "meeting", meetingId, "");
    HttpResponse response;
    response.body = ApiResponse::success();
    return response;
}

HttpResponse MeetingModule::endMeeting(const HttpRequest &request, long long meetingId)
{
    HttpResponse response;
    Meeting meeting;
    if (!m_db->findMeetingById(meetingId, &meeting)) {
        response.body = ApiResponse::error(30001, "meeting not found");
        return response;
    }
    if (meeting.hostId != request.userId) {
        response.body = ApiResponse::error(10004, "permission denied");
        return response;
    }
    meeting.status = 2;
    m_db->updateMeeting(meeting);
    response.body = ApiResponse::success();
    return response;
}

HttpResponse MeetingModule::lockMeeting(const HttpRequest &request, long long meetingId)
{
    HttpResponse response;
    Meeting meeting;
    if (!m_db->findMeetingById(meetingId, &meeting)) {
        response.body = ApiResponse::error(30001, "meeting not found");
        return response;
    }
    std::map<std::string, std::string> body = json::parseFlatObject(request.body);
    meeting.locked = body["locked"] == "true";
    m_db->updateMeeting(meeting);
    response.body = ApiResponse::success();
    return response;
}


