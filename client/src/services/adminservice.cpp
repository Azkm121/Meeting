#include "adminservice.h"

#include <QJsonObject>
#include <QNetworkReply>
#include "apihttpclient.h"

AdminService::AdminService(ApiHttpClient *client, QObject *parent)
    : QObject(parent),
      m_client(client)
{
}

void AdminService::listUsers()
{
    QNetworkReply *reply = m_client->get("/admin/users");
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit rawJsonLoaded(error, data);
        reply->deleteLater();
    });
}

static void postAdminUserAction(ApiHttpClient *client, QObject *receiver, const char *signal, qint64 userId, const QString &actionPath)
{
    Q_UNUSED(signal);
    QNetworkReply *reply = client->post(QStringLiteral("/admin/users/%1/%2").arg(userId).arg(actionPath));
    QObject::connect(reply, &QNetworkReply::finished, receiver, [receiver, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        QMetaObject::invokeMethod(receiver, "rawJsonLoaded", Qt::DirectConnection,
                                  Q_ARG(ApiError, error), Q_ARG(QJsonObject, data));
        reply->deleteLater();
    });
}

void AdminService::listOnlineUsers()
{
    QNetworkReply *reply = m_client->get("/admin/online-users");
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit rawJsonLoaded(error, data);
        reply->deleteLater();
    });
}

void AdminService::listActiveMeetings()
{
    QNetworkReply *reply = m_client->get("/admin/active-meetings");
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit rawJsonLoaded(error, data);
        reply->deleteLater();
    });
}

void AdminService::listOperationLogs()
{
    QNetworkReply *reply = m_client->get("/admin/operation-logs");
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit rawJsonLoaded(error, data);
        reply->deleteLater();
    });
}
void AdminService::getSystemStatus()
{
    QNetworkReply *reply = m_client->get("/admin/system-status");
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit rawJsonLoaded(error, data);
        reply->deleteLater();
    });
}

void AdminService::blacklistUser(qint64 userId)
{
    postAdminUserAction(m_client, this, SIGNAL(rawJsonLoaded(ApiError,QJsonObject)), userId, QStringLiteral("blacklist"));
}

void AdminService::unblacklistUser(qint64 userId)
{
    postAdminUserAction(m_client, this, SIGNAL(rawJsonLoaded(ApiError,QJsonObject)), userId, QStringLiteral("unblacklist"));
}

void AdminService::disableUser(qint64 userId)
{
    postAdminUserAction(m_client, this, SIGNAL(rawJsonLoaded(ApiError,QJsonObject)), userId, QStringLiteral("disable"));
}

void AdminService::enableUser(qint64 userId)
{
    postAdminUserAction(m_client, this, SIGNAL(rawJsonLoaded(ApiError,QJsonObject)), userId, QStringLiteral("enable"));
}

void AdminService::kickUser(qint64 userId)
{
    postAdminUserAction(m_client, this, SIGNAL(rawJsonLoaded(ApiError,QJsonObject)), userId, QStringLiteral("kick"));
}