#include "member_module.h"

#include <cstdlib>
#include "api_response.h"
#include "json.h"
#include "serializers.h"

MemberModule::MemberModule(InMemoryDatabase *db) : m_db(db)
{
}

void MemberModule::registerRoutes(Router *router)
{
    router->add("GET", "/meetings/{meeting_id}/members", [this](const HttpRequest &, const std::map<std::string, std::string> &p) {
        return listMembers(std::atoll(p.at("meeting_id").c_str()));
    });
    router->add("POST", "/meetings/{meeting_id}/members/{user_id}/mute", [this](const HttpRequest &req, const std::map<std::string, std::string> &p) {
        return muteMember(req, std::atoll(p.at("meeting_id").c_str()), std::atoll(p.at("user_id").c_str()));
    });
    router->add("POST", "/meetings/{meeting_id}/members/mute-all", [this](const HttpRequest &req, const std::map<std::string, std::string> &p) {
        return muteAll(req, std::atoll(p.at("meeting_id").c_str()));
    });
    router->add("POST", "/meetings/{meeting_id}/members/{user_id}/kick", [this](const HttpRequest &, const std::map<std::string, std::string> &p) {
        return kickMember(std::atoll(p.at("meeting_id").c_str()), std::atoll(p.at("user_id").c_str()));
    });
    router->add("POST", "/meetings/{meeting_id}/host/transfer", [this](const HttpRequest &req, const std::map<std::string, std::string> &p) {
        std::map<std::string, std::string> body = json::parseFlatObject(req.body);
        return transferHost(std::atoll(p.at("meeting_id").c_str()), std::atoll(body["target_user_id"].c_str()));
    });
    router->add("GET", "/meetings/{meeting_id}/waiting-room", [this](const HttpRequest &, const std::map<std::string, std::string> &p) {
        const long long meetingId = std::atoll(p.at("meeting_id").c_str());
        std::vector<WaitingRoomEntry> entries = m_db->listWaitingRoom(meetingId);
        std::vector<std::string> items;
        for (size_t i = 0; i < entries.size(); ++i) {
            items.push_back(waitingRoomEntryToJson(entries[i]));
        }
        HttpResponse response;
        response.body = ApiResponse::success(json::array(items));
        return response;
    });
    router->add("POST", "/meetings/{meeting_id}/waiting-room/{user_id}/approve", [this](const HttpRequest &req, const std::map<std::string, std::string> &p) {
        const long long meetingId = std::atoll(p.at("meeting_id").c_str());
        const long long userId = std::atoll(p.at("user_id").c_str());
        std::map<std::string, std::string> body = json::parseFlatObject(req.body);
        const bool approved = body.find("approved") == body.end() || body["approved"] == "true";
        WaitingRoomEntry entry;
        HttpResponse response;
        if (!m_db->approveWaitingRoomEntry(meetingId, userId, &entry)) {
            response.body = ApiResponse::error(20001, "waiting user not found");
            return response;
        }
        entry.status = approved ? "approved" : "rejected";
        if (approved) {
            m_db->upsertMember(meetingId, userId, entry.nickname, "member", "online");
        } else {
            m_db->upsertMember(meetingId, userId, entry.nickname, "member", "rejected");
        }
        m_db->addOperationLog(0, approved ? "APPROVE_WAITING" : "REJECT_WAITING", "meeting", meetingId, entry.nickname);
        response.body = ApiResponse::success(waitingRoomEntryToJson(entry));
        return response;
    });
}

HttpResponse MemberModule::listMembers(long long meetingId)
{
    std::vector<MeetingMember> members = m_db->listMembers(meetingId);
    std::vector<std::string> items;
    for (size_t i = 0; i < members.size(); ++i) {
        items.push_back(memberToJson(members[i]));
    }
    HttpResponse response;
    response.body = ApiResponse::success(json::array(items));
    return response;
}

HttpResponse MemberModule::muteMember(const HttpRequest &request, long long meetingId, long long userId)
{
    std::map<std::string, std::string> body = json::parseFlatObject(request.body);
    MeetingMember member;
    HttpResponse response;
    if (!m_db->findMember(meetingId, userId, &member)) {
        response.body = ApiResponse::error(20001, "member not found");
        return response;
    }
    if (body.find("audio_muted") != body.end()) member.audioMuted = body["audio_muted"] == "true";
    if (body.find("video_muted") != body.end()) member.videoMuted = body["video_muted"] == "true";
    m_db->updateMember(member);
    response.body = ApiResponse::success();
    return response;
}

HttpResponse MemberModule::muteAll(const HttpRequest &request, long long meetingId)
{
    std::map<std::string, std::string> body = json::parseFlatObject(request.body);
    bool muted = body["audio_muted"] == "true";
    std::vector<MeetingMember> members = m_db->listMembers(meetingId);
    for (size_t i = 0; i < members.size(); ++i) {
        members[i].audioMuted = muted;
        m_db->updateMember(members[i]);
    }
    HttpResponse response;
    response.body = ApiResponse::success();
    return response;
}

HttpResponse MemberModule::kickMember(long long meetingId, long long userId)
{
    m_db->removeMember(meetingId, userId);
    m_db->addOperationLog(0, "KICK_MEMBER", "meeting", meetingId, std::to_string(userId));
    HttpResponse response;
    response.body = ApiResponse::success();
    return response;
}

HttpResponse MemberModule::transferHost(long long meetingId, long long targetUserId)
{
    HttpResponse response;
    Meeting meeting;
    if (!m_db->findMeetingById(meetingId, &meeting)) {
        response.body = ApiResponse::error(30001, "meeting not found");
        return response;
    }
    meeting.hostId = targetUserId;
    m_db->updateMeeting(meeting);
    m_db->addOperationLog(0, "TRANSFER_HOST", "meeting", meetingId, std::to_string(targetUserId));
    MeetingMember member;
    if (m_db->findMember(meetingId, targetUserId, &member)) {
        member.role = "host";
        m_db->updateMember(member);
    }
    response.body = ApiResponse::success();
    return response;
}
