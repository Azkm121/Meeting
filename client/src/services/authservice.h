#ifndef AUTHSERVICE_H
#define AUTHSERVICE_H

#include <QObject>
#include "apitypes.h"

class ApiHttpClient;
class UserSession;

class AuthService : public QObject
{
    Q_OBJECT

public:
    explicit AuthService(ApiHttpClient *client,
                         UserSession *session,
                         QObject *parent = 0);

    void registerUser(const QString &username,
                      const QString &password,
                      const QString &nickname,
                      const QString &email);
    void login(const QString &username,
               const QString &password,
               const QString &deviceId);
    void logout();
    void refreshToken(const QString &refreshToken);

signals:
    void registerFinished(const ApiError &error, const UserProfile &user);
    void loginFinished(const ApiError &error, const ServerEndpoint &signalingServer);
    void logoutFinished(const ApiError &error);
    void refreshFinished(const ApiError &error);

private:
    ApiHttpClient *m_client;
    UserSession *m_session;
};

#endif
