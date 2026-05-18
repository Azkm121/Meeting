#include "memberservice.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QNetworkReply>
#include "apihttpclient.h"

MemberService::MemberService(ApiHttpClient *client, QObject *parent)
    : QObject(parent),
      m_client(client)
{
}

void MemberService::listMembers(qint64 meetingId)
{
    QNetworkReply *reply = m_client->get(QStringLiteral("/meetings/%1/members").arg(meetingId));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        QList<MeetingMember> members;
        const QJsonArray items = data.value("items").toArray();
        for (int i = 0; i < items.size(); ++i) {
            members.append(MeetingMember::fromJson(items.at(i).toObject()));
        }
        emit membersLoaded(error, members);
        reply->deleteLater();
    });
}

void MemberService::muteMember(qint64 meetingId, qint64 userId, bool audioMuted, bool videoMuted)
{
    QJsonObject body;
    body.insert("audio_muted", audioMuted);
    body.insert("video_muted", videoMuted);

    QNetworkReply *reply = m_client->post(
        QStringLiteral("/meetings/%1/members/%2/mute").arg(meetingId).arg(userId), body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit operationFinished(error);
        reply->deleteLater();
    });
}

void MemberService::muteAll(qint64 meetingId, bool audioMuted, bool allowSelfUnmute)
{
    QJsonObject body;
    body.insert("audio_muted", audioMuted);
    body.insert("allow_self_unmute", allowSelfUnmute);

    QNetworkReply *reply = m_client->post(
        QStringLiteral("/meetings/%1/members/mute-all").arg(meetingId), body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit operationFinished(error);
        reply->deleteLater();
    });
}

void MemberService::kickMember(qint64 meetingId, qint64 userId)
{
    QNetworkReply *reply = m_client->post(
        QStringLiteral("/meetings/%1/members/%2/kick").arg(meetingId).arg(userId));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit operationFinished(error);
        reply->deleteLater();
    });
}

void MemberService::transferHost(qint64 meetingId, qint64 targetUserId)
{
    QJsonObject body;
    body.insert("target_user_id", static_cast<double>(targetUserId));

    QNetworkReply *reply = m_client->post(
        QStringLiteral("/meetings/%1/host/transfer").arg(meetingId), body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit operationFinished(error);
        reply->deleteLater();
    });
}

void MemberService::listWaitingRoom(qint64 meetingId)
{
    QNetworkReply *reply = m_client->get(
        QStringLiteral("/meetings/%1/waiting-room").arg(meetingId));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        QList<MeetingMember> members;
        const QJsonArray items = data.value("items").toArray();
        for (int i = 0; i < items.size(); ++i) {
            members.append(MeetingMember::fromJson(items.at(i).toObject()));
        }
        emit waitingRoomLoaded(error, members);
        reply->deleteLater();
    });
}

void MemberService::approveWaitingMember(qint64 meetingId, qint64 userId, bool approved, const QString &reason)
{
    QJsonObject body;
    body.insert("approved", approved);
    body.insert("reason", reason);

    QNetworkReply *reply = m_client->post(
        QStringLiteral("/meetings/%1/waiting-room/%2/approve").arg(meetingId).arg(userId), body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit operationFinished(error);
        reply->deleteLater();
    });
}
