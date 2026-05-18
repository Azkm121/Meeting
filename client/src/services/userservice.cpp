#include "userservice.h"

#include <QJsonObject>
#include <QNetworkReply>
#include "apihttpclient.h"

UserService::UserService(ApiHttpClient *client, QObject *parent)
    : QObject(parent),
      m_client(client)
{
}

void UserService::getCurrentUser()
{
    QNetworkReply *reply = m_client->get("/users/me");
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit currentUserLoaded(error, UserProfile::fromJson(data));
        reply->deleteLater();
    });
}

void UserService::updateProfile(const QString &nickname,
                                const QString &avatarUrl,
                                const QString &email,
                                const QString &phone)
{
    QJsonObject body;
    body.insert("nickname", nickname);
    body.insert("avatar_url", avatarUrl);
    body.insert("email", email);
    body.insert("phone", phone);

    QNetworkReply *reply = m_client->put("/users/me", body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit operationFinished(error);
        reply->deleteLater();
    });
}

void UserService::changePassword(const QString &oldPassword, const QString &newPassword)
{
    QJsonObject body;
    body.insert("old_password", oldPassword);
    body.insert("new_password", newPassword);

    QNetworkReply *reply = m_client->put("/users/me/password", body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit operationFinished(error);
        reply->deleteLater();
    });
}
