#ifndef USERSESSION_H
#define USERSESSION_H

#include <QObject>
#include "apitypes.h"

class UserSession : public QObject
{
    Q_OBJECT

public:
    explicit UserSession(QObject *parent = 0);

    bool isLoggedIn() const;
    QString accessToken() const;
    QString refreshToken() const;
    UserProfile user() const;

    void setLoginState(const QString &accessToken,
                       const QString &refreshToken,
                       const UserProfile &user);
    void clear();

signals:
    void sessionChanged();

private:
    QString m_accessToken;
    QString m_refreshToken;
    UserProfile m_user;
};

#endif
