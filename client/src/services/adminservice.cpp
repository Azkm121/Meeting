#include "adminservice.h"

#include <QJsonObject>
#include <QNetworkReply>
#include "apihttpclient.h"

AdminService::AdminService(ApiHttpClient *client, QObject *parent)
    : QObject(parent),
      m_client(client)
{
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
