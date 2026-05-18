#include "clientmonitorservice.h"

#include <QJsonObject>
#include <QNetworkReply>
#include "apihttpclient.h"

ClientMonitorService::ClientMonitorService(ApiHttpClient *client, QObject *parent)
    : QObject(parent),
      m_client(client)
{
}

void ClientMonitorService::sendHeartbeat(qint64 currentMeetingId)
{
    QJsonObject body;
    if (currentMeetingId > 0) {
        body.insert("current_meeting_id", static_cast<double>(currentMeetingId));
    }
    body.insert("client_time", QDateTime::currentDateTime().toString(Qt::ISODate));

    QNetworkReply *reply = m_client->post("/client/heartbeat", body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit operationFinished(error);
        reply->deleteLater();
    });
}

void ClientMonitorService::reportNetworkQuality(qint64 meetingId,
                                                int rttMs,
                                                double packetLossRate,
                                                int jitterMs,
                                                int uplinkKbps,
                                                int downlinkKbps,
                                                const QString &suggestedVideoLevel)
{
    QJsonObject body;
    body.insert("meeting_id", static_cast<double>(meetingId));
    body.insert("rtt_ms", rttMs);
    body.insert("packet_loss_rate", packetLossRate);
    body.insert("jitter_ms", jitterMs);
    body.insert("uplink_kbps", uplinkKbps);
    body.insert("downlink_kbps", downlinkKbps);
    body.insert("suggested_video_level", suggestedVideoLevel);

    QNetworkReply *reply = m_client->post("/client/network-quality", body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit operationFinished(error);
        reply->deleteLater();
    });
}
