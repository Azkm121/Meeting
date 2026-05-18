#ifndef USERSERVICE_H
#define USERSERVICE_H

#include <QObject>
#include "apitypes.h"

class ApiHttpClient;

class UserService : public QObject
{
    Q_OBJECT

public:
    explicit UserService(ApiHttpClient *client, QObject *parent = 0);

    void getCurrentUser();
    void updateProfile(const QString &nickname,
                       const QString &avatarUrl,
                       const QString &email,
                       const QString &phone);
    void changePassword(const QString &oldPassword, const QString &newPassword);

signals:
    void currentUserLoaded(const ApiError &error, const UserProfile &user);
    void operationFinished(const ApiError &error);

private:
    ApiHttpClient *m_client;
};

#endif
