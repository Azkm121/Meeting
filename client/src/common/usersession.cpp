#include "usersession.h"

UserSession::UserSession(QObject *parent)
    : QObject(parent)
{
}

bool UserSession::isLoggedIn() const
{
    return !m_accessToken.isEmpty();
}

QString UserSession::accessToken() const
{
    return m_accessToken;
}

QString UserSession::refreshToken() const
{
    return m_refreshToken;
}

UserProfile UserSession::user() const
{
    return m_user;
}

void UserSession::setLoginState(const QString &accessToken,
                                const QString &refreshToken,
                                const UserProfile &user)
{
    m_accessToken = accessToken;
    m_refreshToken = refreshToken;
    m_user = user;
    emit sessionChanged();
}

void UserSession::clear()
{
    m_accessToken.clear();
    m_refreshToken.clear();
    m_user = UserProfile();
    emit sessionChanged();
}
