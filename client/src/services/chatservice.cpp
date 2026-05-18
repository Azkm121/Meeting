#include "chatservice.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QNetworkReply>
#include <QUrlQuery>
#include "apihttpclient.h"

ChatService::ChatService(ApiHttpClient *client, QObject *parent)
    : QObject(parent),
      m_client(client)
{
}

void ChatService::listMessages(qint64 meetingId, int page, int pageSize)
{
    QUrlQuery query;
    query.addQueryItem("page", QString::number(page));
    query.addQueryItem("page_size", QString::number(pageSize));

    QNetworkReply *reply = m_client->get(QStringLiteral("/meetings/%1/messages").arg(meetingId), query);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        QList<ChatMessage> messages;
        const QJsonArray items = data.value("items").toArray();
        for (int i = 0; i < items.size(); ++i) {
            messages.append(ChatMessage::fromJson(items.at(i).toObject()));
        }
        emit messagesLoaded(error, messages);
        reply->deleteLater();
    });
}

void ChatService::sendTextMessage(qint64 meetingId, const QString &content)
{
    QJsonObject body;
    body.insert("content", content);
    body.insert("msg_type", "text");

    QNetworkReply *reply = m_client->post(QStringLiteral("/meetings/%1/messages").arg(meetingId), body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit messageSent(error, ChatMessage::fromJson(data));
        reply->deleteLater();
    });
}

void ChatService::pinMessage(qint64 meetingId, qint64 messageId, bool pinned)
{
    QJsonObject body;
    body.insert("pinned", pinned);

    QNetworkReply *reply = m_client->post(
        QStringLiteral("/meetings/%1/messages/%2/pin").arg(meetingId).arg(messageId), body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit operationFinished(error);
        reply->deleteLater();
    });
}
