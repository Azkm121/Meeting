#include "minutesservice.h"

#include <QJsonObject>
#include <QNetworkReply>
#include "apihttpclient.h"

MinutesService::MinutesService(ApiHttpClient *client, QObject *parent)
    : QObject(parent),
      m_client(client)
{
}

void MinutesService::getMinutes(qint64 meetingId)
{
    QNetworkReply *reply = m_client->get(QStringLiteral("/meetings/%1/minutes").arg(meetingId));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit rawJsonLoaded(error, data);
        reply->deleteLater();
    });
}

void MinutesService::saveMinutes(qint64 meetingId, const QString &summary, const QString &conclusion)
{
    QJsonObject body;
    body.insert("summary", summary);
    body.insert("conclusion", conclusion);

    QNetworkReply *reply = m_client->put(QStringLiteral("/meetings/%1/minutes").arg(meetingId), body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit operationFinished(error);
        reply->deleteLater();
    });
}

void MinutesService::createTodo(qint64 meetingId, const QString &title, qint64 assigneeId, const QDateTime &deadline)
{
    QJsonObject body;
    body.insert("title", title);
    if (assigneeId > 0) {
        body.insert("assignee_id", static_cast<double>(assigneeId));
    }
    if (deadline.isValid()) {
        body.insert("deadline", deadline.toString(Qt::ISODate));
    }

    QNetworkReply *reply = m_client->post(QStringLiteral("/meetings/%1/todos").arg(meetingId), body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit rawJsonLoaded(error, data);
        reply->deleteLater();
    });
}

void MinutesService::listTodos(qint64 meetingId)
{
    QNetworkReply *reply = m_client->get(QStringLiteral("/meetings/%1/todos").arg(meetingId));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit rawJsonLoaded(error, data);
        reply->deleteLater();
    });
}

void MinutesService::updateTodo(qint64 todoId, const QJsonObject &body)
{
    QNetworkReply *reply = m_client->put(QStringLiteral("/todos/%1").arg(todoId), body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit operationFinished(error);
        reply->deleteLater();
    });
}
