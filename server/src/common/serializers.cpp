#include "serializers.h"

#include "json.h"

std::string userToJson(const User &user)
{
    return json::object({
        {"id", json::number(user.id)},
        {"username", json::quote(user.username)},
        {"nickname", json::quote(user.nickname)},
        {"avatar_url", json::quote("")},
        {"email", json::quote(user.email)},
        {"phone", json::quote(user.phone)},
        {"status", json::number(user.status)}
    });
}

std::string meetingSummaryToJson(const Meeting &meeting, int memberCount)
{
    return json::object({
        {"id", json::number(meeting.id)},
        {"meeting_no", json::quote(meeting.meetingNo)},
        {"title", json::quote(meeting.title)},
        {"creator_id", json::number(meeting.creatorId)},
        {"host_id", json::number(meeting.hostId)},
        {"status", json::number(meeting.status)},
        {"member_count", json::number(memberCount)},
        {"scheduled_start_time", json::quote(meeting.scheduledStartTime)},
        {"actual_start_time", json::quote("")},
        {"end_time", json::quote("")}
    });
}

std::string memberToJson(const MeetingMember &member)
{
    return json::object({
        {"user_id", json::number(member.userId)},
        {"nickname", json::quote(member.nickname)},
        {"avatar_url", json::quote("")},
        {"role", json::quote(member.role)},
        {"status", json::quote(member.status)},
        {"audio_muted", json::boolean(member.audioMuted)},
        {"video_muted", json::boolean(member.videoMuted)},
        {"sharing_screen", json::boolean(member.sharingScreen)},
        {"joined_at", json::quote("")}
    });
}

std::string meetingDetailToJson(const Meeting &meeting,
                                const std::vector<MeetingMember> &members)
{
    std::vector<std::string> memberJson;
    for (size_t i = 0; i < members.size(); ++i) {
        memberJson.push_back(memberToJson(members[i]));
    }

    return json::object({
        {"id", json::number(meeting.id)},
        {"meeting_no", json::quote(meeting.meetingNo)},
        {"title", json::quote(meeting.title)},
        {"creator_id", json::number(meeting.creatorId)},
        {"host_id", json::number(meeting.hostId)},
        {"status", json::number(meeting.status)},
        {"member_count", json::number(static_cast<int>(members.size()))},
        {"scheduled_start_time", json::quote(meeting.scheduledStartTime)},
        {"actual_start_time", json::quote("")},
        {"end_time", json::quote("")},
        {"is_locked", json::boolean(meeting.locked)},
        {"waiting_room_enabled", json::boolean(meeting.waitingRoomEnabled)},
        {"members", json::array(memberJson)}
    });
}

std::string chatMessageToJson(const ChatMessage &message)
{
    return json::object({
        {"id", json::number(message.id)},
        {"meeting_id", json::number(message.meetingId)},
        {"sender_id", json::number(message.senderId)},
        {"sender_name", json::quote(message.senderName)},
        {"msg_type", json::quote("text")},
        {"content", json::quote(message.content)},
        {"pinned", json::boolean(message.pinned)},
        {"created_at", json::quote("")}
    });
}

std::string meetingFileToJson(const MeetingFileRecord &file)
{
    return json::object({
        {"id", json::number(file.id)},
        {"meeting_id", json::number(file.meetingId)},
        {"uploader_id", json::number(file.uploaderId)},
        {"uploader_name", json::quote(file.uploaderName)},
        {"file_name", json::quote(file.fileName)},
        {"file_size", json::number(file.fileSize)},
        {"file_type", json::quote(file.fileType)},
        {"md5", json::quote(file.md5)},
        {"download_url", json::quote("/api/v1/files/" + json::number(file.id) + "/download")},
        {"created_at", json::quote("")}
    });
}

std::string voteToJson(const Vote &vote)
{
    std::vector<std::string> options;
    for (size_t i = 0; i < vote.options.size(); ++i) {
        options.push_back(json::object({
            {"id", json::number(vote.options[i].id)},
            {"option_text", json::quote(vote.options[i].text)}
        }));
    }
    return json::object({
        {"id", json::number(vote.id)},
        {"meeting_id", json::number(vote.meetingId)},
        {"title", json::quote(vote.title)},
        {"creator_id", json::number(vote.creatorId)},
        {"status", json::quote(vote.open ? "open" : "closed")},
        {"multiple", json::boolean(vote.multiple)},
        {"anonymous", json::boolean(vote.anonymous)},
        {"options", json::array(options)},
        {"created_at", json::quote("")}
    });
}

std::string voteResultToJson(const Vote &vote)
{
    std::vector<std::string> optionResults;
    int total = static_cast<int>(vote.records.size());
    for (size_t i = 0; i < vote.options.size(); ++i) {
        int count = 0;
        for (size_t r = 0; r < vote.records.size(); ++r) {
            for (size_t o = 0; o < vote.records[r].optionIds.size(); ++o) {
                if (vote.records[r].optionIds[o] == vote.options[i].id) {
                    ++count;
                }
            }
        }
        double percent = total == 0 ? 0.0 : (count * 100.0 / total);
        optionResults.push_back(json::object({
            {"option_id", json::number(vote.options[i].id)},
            {"option_text", json::quote(vote.options[i].text)},
            {"count", json::number(count)},
            {"percent", json::number(percent)}
        }));
    }
    return json::object({
        {"vote_id", json::number(vote.id)},
        {"total_count", json::number(total)},
        {"options", json::array(optionResults)}
    });
}

std::string minutesToJson(const MeetingMinutes &minutes)
{
    return json::object({
        {"id", json::number(minutes.id)},
        {"meeting_id", json::number(minutes.meetingId)},
        {"editor_id", json::number(minutes.editorId)},
        {"summary", json::quote(minutes.summary)},
        {"conclusion", json::quote(minutes.conclusion)},
        {"updated_at", json::quote("")}
    });
}

std::string todoToJson(const MeetingTodo &todo)
{
    return json::object({
        {"id", json::number(todo.id)},
        {"meeting_id", json::number(todo.meetingId)},
        {"title", json::quote(todo.title)},
        {"assignee_id", json::number(todo.assigneeId)},
        {"assignee_name", json::quote(todo.assigneeName)},
        {"deadline", json::quote(todo.deadline)},
        {"status", json::number(todo.status)},
        {"created_at", json::quote("")}
    });
}

std::string waitingRoomEntryToJson(const WaitingRoomEntry &entry)
{
    return json::object({
        {"meeting_id", json::number(entry.meetingId)},
        {"user_id", json::number(entry.userId)},
        {"nickname", json::quote(entry.nickname)},
        {"status", json::quote(entry.status)},
        {"created_at", json::quote("")}
    });
}
std::string operationLogToJson(const OperationLog &log)
{
    return json::object({
        {"id", json::number(log.id)},
        {"user_id", json::number(log.userId)},
        {"action", json::quote(log.action)},
        {"target_type", json::quote(log.targetType)},
        {"target_id", json::number(log.targetId)},
        {"detail", json::quote(log.detail)},
        {"created_at", json::quote("")}
    });
}
