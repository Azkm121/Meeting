#include "authservice.h"

#include <QJsonObject>
#include <QNetworkReply>
#include "apihttpclient.h"
#include "usersession.h"

AuthService::AuthService(ApiHttpClient *client,
                         UserSession *session,
                         QObject *parent)
    : QObject(parent),
      m_client(client),
      m_session(session)
{
}

void AuthService::registerUser(const QString &username,
                               const QString &password,
                               const QString &nickname,
                               const QString &email)
{
    QJsonObject body;
    body.insert("username", username);
    body.insert("password", password);
    body.insert("nickname", nickname);
    body.insert("email", email);

    QNetworkReply *reply = m_client->post("/auth/register", body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        emit registerFinished(error, UserProfile::fromJson(data));
        reply->deleteLater();
    });
}

void AuthService::login(const QString &username,
                        const QString &password,
                        const QString &deviceId)
{
    QJsonObject body;
    body.insert("username", username);
    body.insert("password", password);
    body.insert("device_id", deviceId);
    body.insert("client_version", "1.0.0");

    QNetworkReply *reply = m_client->post("/auth/login", body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        const bool ok = ApiHttpClient::parseResponse(reply, &data, &error);
        ServerEndpoint signalingServer;
        if (ok) {
            const QString accessToken = data.value("access_token").toString();
            const QString refreshToken = data.value("refresh_token").toString();
            const UserProfile user = UserProfile::fromJson(data.value("user").toObject());
            signalingServer = ServerEndpoint::fromJson(data.value("signaling_server").toObject());
            m_session->setLoginState(accessToken, refreshToken, user);
        }
        emit loginFinished(error, signalingServer);
        reply->deleteLater();
    });
}

void AuthService::logout()
{
    QNetworkReply *reply = m_client->post("/auth/logout");
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        ApiHttpClient::parseResponse(reply, &data, &error);
        m_session->clear();
        emit logoutFinished(error);
        reply->deleteLater();
    });
}

void AuthService::refreshToken(const QString &refreshToken)
{
    QJsonObject body;
    body.insert("refresh_token", refreshToken);

    QNetworkReply *reply = m_client->post("/auth/token/refresh", body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        QJsonObject data;
        ApiError error;
        const bool ok = ApiHttpClient::parseResponse(reply, &data, &error);
        if (ok) {
            UserProfile user = m_session->user();
            m_session->setLoginState(data.value("access_token").toString(),
                                     data.value("refresh_token").toString(),
                                     user);
        }
        emit refreshFinished(error);
        reply->deleteLater();
    });
}
