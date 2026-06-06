#include "adminservice.h"

#include <QJsonObject>
#include <QNetworkReply>
#include "apihttpclient.h"

AdminService::AdminService(ApiHttpClient *client, QObject *parent)
    : QObject(parent),
      m_client(client)
{
}

static void handleAdminReply(AdminService *service, QNetworkReply *reply)
{
    QObject::connect(reply, &QNetworkReply::finished, service, [service, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit service->rawJsonLoaded(error, data);
        reply->deleteLater();
    });
}

void AdminService::listUsers()
{
    handleAdminReply(this, m_client->get("/admin/users"));
}

void AdminService::listOnlineUsers()
{
    handleAdminReply(this, m_client->get("/admin/online-users"));
}

void AdminService::listActiveMeetings()
{
    handleAdminReply(this, m_client->get("/admin/active-meetings"));
}

void AdminService::listOperationLogs()
{
    handleAdminReply(this, m_client->get("/admin/operation-logs"));
}

void AdminService::getSystemStatus()
{
    handleAdminReply(this, m_client->get("/admin/system-status"));
}

void AdminService::blacklistUser(qint64 userId)
{
    handleAdminReply(this, m_client->post(QStringLiteral("/admin/users/%1/blacklist").arg(userId)));
}

void AdminService::unblacklistUser(qint64 userId)
{
    handleAdminReply(this, m_client->post(QStringLiteral("/admin/users/%1/unblacklist").arg(userId)));
}

void AdminService::disableUser(qint64 userId)
{
    handleAdminReply(this, m_client->post(QStringLiteral("/admin/users/%1/disable").arg(userId)));
}

void AdminService::enableUser(qint64 userId)
{
    handleAdminReply(this, m_client->post(QStringLiteral("/admin/users/%1/enable").arg(userId)));
}

void AdminService::kickUser(qint64 userId)
{
    handleAdminReply(this, m_client->post(QStringLiteral("/admin/users/%1/kick").arg(userId)));
}
