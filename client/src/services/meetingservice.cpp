#include "meetingservice.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QNetworkReply>
#include <QUrlQuery>
#include "apihttpclient.h"

MeetingService::MeetingService(ApiHttpClient *client, QObject *parent)
    : QObject(parent),
      m_client(client)
{
}

void MeetingService::createMeeting(const QString &title,
                                   const QString &password,
                                   bool waitingRoomEnabled,
                                   const QDateTime &scheduledStartTime)
{
    QJsonObject body;
    body.insert("title", title);
    body.insert("password", password);
    body.insert("waiting_room_enabled", waitingRoomEnabled);
    if (scheduledStartTime.isValid()) {
        body.insert("scheduled_start_time", scheduledStartTime.toString(Qt::ISODate));
    }

    QNetworkReply *reply = m_client->post("/meetings", body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit meetingCreated(error, MeetingDetail::fromJson(data));
        reply->deleteLater();
    });
}

void MeetingService::joinMeeting(const QString &meetingNo,
                                 const QString &password,
                                 bool audioEnabled,
                                 bool videoEnabled)
{
    QJsonObject media;
    media.insert("audio", audioEnabled);
    media.insert("video", videoEnabled);

    QJsonObject body;
    body.insert("meeting_no", meetingNo);
    body.insert("password", password);
    body.insert("client_media", media);

    QNetworkReply *reply = m_client->post("/meetings/join", body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit meetingJoined(error, JoinMeetingResult::fromJson(data));
        reply->deleteLater();
    });
}

void MeetingService::listMeetingHistory(int page, int pageSize, int status)
{
    QUrlQuery query;
    query.addQueryItem("page", QString::number(page));
    query.addQueryItem("page_size", QString::number(pageSize));
    if (status >= 0) {
        query.addQueryItem("status", QString::number(status));
    }

    QNetworkReply *reply = m_client->get("/meetings", query);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);

        QList<MeetingSummary> meetings;
        const QJsonArray items = data.value("items").toArray();
        for (int i = 0; i < items.size(); ++i) {
            meetings.append(MeetingSummary::fromJson(items.at(i).toObject()));
        }
        emit historyLoaded(error, meetings);
        reply->deleteLater();
    });
}

void MeetingService::getMeetingDetail(qint64 meetingId)
{
    QNetworkReply *reply = m_client->get(meetingPath(meetingId));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit detailLoaded(error, MeetingDetail::fromJson(data));
        reply->deleteLater();
    });
}

void MeetingService::leaveMeeting(qint64 meetingId)
{
    QNetworkReply *reply = m_client->post(meetingPath(meetingId, "/leave"));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit operationFinished(error);
        reply->deleteLater();
    });
}

void MeetingService::endMeeting(qint64 meetingId)
{
    QNetworkReply *reply = m_client->post(meetingPath(meetingId, "/end"));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit operationFinished(error);
        reply->deleteLater();
    });
}

void MeetingService::setMeetingLock(qint64 meetingId, bool locked)
{
    QJsonObject body;
    body.insert("locked", locked);

    QNetworkReply *reply = m_client->post(meetingPath(meetingId, "/lock"), body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit operationFinished(error);
        reply->deleteLater();
    });
}

QString MeetingService::meetingPath(qint64 meetingId, const QString &suffix) const
{
    return QStringLiteral("/meetings/%1%2").arg(meetingId).arg(suffix);
}
