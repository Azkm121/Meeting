#ifndef APITYPES_H
#define APITYPES_H

#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>
#include <QMetaType>
#include <QString>

struct ApiError
{
    int code;
    QString message;

    ApiError(int errorCode = 0, const QString &errorMessage = QString());
    bool ok() const;
};

struct ServerEndpoint
{
    QString protocol;
    QString host;
    int port;
    QString path;

    ServerEndpoint();
    static ServerEndpoint fromJson(const QJsonObject &json);
};

struct MediaServerEndpoint
{
    QString protocol;
    QString host;
    int port;
    QString roomToken;

    MediaServerEndpoint();
    static MediaServerEndpoint fromJson(const QJsonObject &json);
};

struct UserProfile
{
    qint64 id;
    QString username;
    QString nickname;
    QString avatarUrl;
    QString email;
    QString phone;
    int status;

    UserProfile();
    static UserProfile fromJson(const QJsonObject &json);
};

struct MeetingMember
{
    qint64 userId;
    QString nickname;
    QString avatarUrl;
    QString role;
    QString status;
    bool audioMuted;
    bool videoMuted;
    bool sharingScreen;
    QDateTime joinedAt;

    MeetingMember();
    static MeetingMember fromJson(const QJsonObject &json);
};

struct MeetingSummary
{
    qint64 id;
    QString meetingNo;
    QString title;
    qint64 creatorId;
    qint64 hostId;
    int status;
    int memberCount;
    QDateTime scheduledStartTime;
    QDateTime actualStartTime;
    QDateTime endTime;

    MeetingSummary();
    static MeetingSummary fromJson(const QJsonObject &json);
};

struct MeetingDetail
{
    MeetingSummary summary;
    bool locked;
    bool waitingRoomEnabled;
    QList<MeetingMember> members;

    MeetingDetail();
    static MeetingDetail fromJson(const QJsonObject &json);
};

struct JoinMeetingResult
{
    QString joinStatus;
    MeetingDetail meeting;
    MeetingMember selfMember;
    ServerEndpoint signalingServer;
    MediaServerEndpoint mediaServer;

    static JoinMeetingResult fromJson(const QJsonObject &json);
};

struct ChatMessage
{
    qint64 id;
    qint64 meetingId;
    qint64 senderId;
    QString senderName;
    QString msgType;
    QString content;
    bool pinned;
    QDateTime createdAt;

    ChatMessage();
    static ChatMessage fromJson(const QJsonObject &json);
};

struct MeetingFile
{
    qint64 id;
    qint64 meetingId;
    qint64 uploaderId;
    QString uploaderName;
    QString fileName;
    qint64 fileSize;
    QString fileType;
    QString md5;
    QString downloadUrl;
    QDateTime createdAt;

    MeetingFile();
    static MeetingFile fromJson(const QJsonObject &json);
};

QDateTime parseDateTime(const QString &value);

Q_DECLARE_METATYPE(ApiError)
Q_DECLARE_METATYPE(ServerEndpoint)
Q_DECLARE_METATYPE(MediaServerEndpoint)
Q_DECLARE_METATYPE(UserProfile)
Q_DECLARE_METATYPE(MeetingMember)
Q_DECLARE_METATYPE(MeetingSummary)
Q_DECLARE_METATYPE(MeetingDetail)
Q_DECLARE_METATYPE(JoinMeetingResult)
Q_DECLARE_METATYPE(ChatMessage)
Q_DECLARE_METATYPE(QList<MeetingMember>)
Q_DECLARE_METATYPE(QList<MeetingSummary>)
Q_DECLARE_METATYPE(QList<ChatMessage>)

#endif
