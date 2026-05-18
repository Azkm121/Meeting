#include "apitypes.h"

ApiError::ApiError(int errorCode, const QString &errorMessage)
    : code(errorCode),
      message(errorMessage)
{
}

bool ApiError::ok() const
{
    return code == 0;
}

ServerEndpoint::ServerEndpoint()
    : port(0)
{
}

ServerEndpoint ServerEndpoint::fromJson(const QJsonObject &json)
{
    ServerEndpoint endpoint;
    endpoint.protocol = json.value("protocol").toString();
    endpoint.host = json.value("host").toString();
    endpoint.port = json.value("port").toInt();
    endpoint.path = json.value("path").toString();
    return endpoint;
}

MediaServerEndpoint::MediaServerEndpoint()
    : port(0)
{
}

MediaServerEndpoint MediaServerEndpoint::fromJson(const QJsonObject &json)
{
    MediaServerEndpoint endpoint;
    endpoint.protocol = json.value("protocol").toString();
    endpoint.host = json.value("host").toString();
    endpoint.port = json.value("port").toInt();
    endpoint.roomToken = json.value("room_token").toString();
    return endpoint;
}

UserProfile::UserProfile()
    : id(0),
      status(0)
{
}

UserProfile UserProfile::fromJson(const QJsonObject &json)
{
    UserProfile profile;
    profile.id = static_cast<qint64>(json.value("id").toDouble());
    profile.username = json.value("username").toString();
    profile.nickname = json.value("nickname").toString();
    profile.avatarUrl = json.value("avatar_url").toString();
    profile.email = json.value("email").toString();
    profile.phone = json.value("phone").toString();
    profile.status = json.value("status").toInt();
    return profile;
}

MeetingMember::MeetingMember()
    : userId(0),
      audioMuted(false),
      videoMuted(false),
      sharingScreen(false)
{
}

MeetingMember MeetingMember::fromJson(const QJsonObject &json)
{
    MeetingMember member;
    member.userId = static_cast<qint64>(json.value("user_id").toDouble());
    member.nickname = json.value("nickname").toString();
    member.avatarUrl = json.value("avatar_url").toString();
    member.role = json.value("role").toString();
    member.status = json.value("status").toString();
    member.audioMuted = json.value("audio_muted").toBool();
    member.videoMuted = json.value("video_muted").toBool();
    member.sharingScreen = json.value("sharing_screen").toBool();
    member.joinedAt = parseDateTime(json.value("joined_at").toString());
    return member;
}

MeetingSummary::MeetingSummary()
    : id(0),
      creatorId(0),
      hostId(0),
      status(0),
      memberCount(0)
{
}

MeetingSummary MeetingSummary::fromJson(const QJsonObject &json)
{
    MeetingSummary summary;
    summary.id = static_cast<qint64>(json.value("id").toDouble());
    summary.meetingNo = json.value("meeting_no").toString();
    summary.title = json.value("title").toString();
    summary.creatorId = static_cast<qint64>(json.value("creator_id").toDouble());
    summary.hostId = static_cast<qint64>(json.value("host_id").toDouble());
    summary.status = json.value("status").toInt();
    summary.memberCount = json.value("member_count").toInt();
    summary.scheduledStartTime = parseDateTime(json.value("scheduled_start_time").toString());
    summary.actualStartTime = parseDateTime(json.value("actual_start_time").toString());
    summary.endTime = parseDateTime(json.value("end_time").toString());
    return summary;
}

MeetingDetail::MeetingDetail()
    : locked(false),
      waitingRoomEnabled(false)
{
}

MeetingDetail MeetingDetail::fromJson(const QJsonObject &json)
{
    MeetingDetail detail;
    detail.summary = MeetingSummary::fromJson(json);
    detail.locked = json.value("is_locked").toBool();
    detail.waitingRoomEnabled = json.value("waiting_room_enabled").toBool();

    const QJsonArray members = json.value("members").toArray();
    for (int i = 0; i < members.size(); ++i) {
        detail.members.append(MeetingMember::fromJson(members.at(i).toObject()));
    }
    return detail;
}

JoinMeetingResult JoinMeetingResult::fromJson(const QJsonObject &json)
{
    JoinMeetingResult result;
    result.joinStatus = json.value("join_status").toString();
    result.meeting = MeetingDetail::fromJson(json.value("meeting").toObject());
    result.selfMember = MeetingMember::fromJson(json.value("self_member").toObject());
    result.signalingServer = ServerEndpoint::fromJson(json.value("signaling_server").toObject());
    result.mediaServer = MediaServerEndpoint::fromJson(json.value("media_server").toObject());
    return result;
}

ChatMessage::ChatMessage()
    : id(0),
      meetingId(0),
      senderId(0),
      pinned(false)
{
}

ChatMessage ChatMessage::fromJson(const QJsonObject &json)
{
    ChatMessage message;
    message.id = static_cast<qint64>(json.value("id").toDouble());
    message.meetingId = static_cast<qint64>(json.value("meeting_id").toDouble());
    message.senderId = static_cast<qint64>(json.value("sender_id").toDouble());
    message.senderName = json.value("sender_name").toString();
    message.msgType = json.value("msg_type").toString();
    message.content = json.value("content").toString();
    message.pinned = json.value("pinned").toBool();
    message.createdAt = parseDateTime(json.value("created_at").toString());
    return message;
}

MeetingFile::MeetingFile()
    : id(0),
      meetingId(0),
      uploaderId(0),
      fileSize(0)
{
}

MeetingFile MeetingFile::fromJson(const QJsonObject &json)
{
    MeetingFile file;
    file.id = static_cast<qint64>(json.value("id").toDouble());
    file.meetingId = static_cast<qint64>(json.value("meeting_id").toDouble());
    file.uploaderId = static_cast<qint64>(json.value("uploader_id").toDouble());
    file.uploaderName = json.value("uploader_name").toString();
    file.fileName = json.value("file_name").toString();
    file.fileSize = static_cast<qint64>(json.value("file_size").toDouble());
    file.fileType = json.value("file_type").toString();
    file.md5 = json.value("md5").toString();
    file.downloadUrl = json.value("download_url").toString();
    file.createdAt = parseDateTime(json.value("created_at").toString());
    return file;
}

QDateTime parseDateTime(const QString &value)
{
    if (value.isEmpty()) {
        return QDateTime();
    }

    QDateTime dt = QDateTime::fromString(value, Qt::ISODate);
    if (!dt.isValid()) {
        dt = QDateTime::fromString(value, "yyyy-MM-dd hh:mm:ss");
    }
    return dt;
}
