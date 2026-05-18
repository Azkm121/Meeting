#ifndef LOGINWINDOW_H
#define LOGINWINDOW_H

#include <QWidget>
#include <QUrl>
#include "apitypes.h"

class AuthService;
class QLineEdit;
class QPushButton;
class QLabel;

class LoginWindow : public QWidget
{
    Q_OBJECT

public:
    explicit LoginWindow(AuthService *authService, QWidget *parent = 0);

signals:
    void apiBaseUrlChanged(const QUrl &url);
    void loginSucceeded(const ServerEndpoint &signalingServer);

private slots:
    void onLoginClicked();
    void onRegisterClicked();
    void onLoginFinished(const ApiError &error, const ServerEndpoint &signalingServer);
    void onRegisterFinished(const ApiError &error, const UserProfile &user);

private:
    void setBusy(bool busy);

private:
    AuthService *m_authService;
    QLineEdit *m_serverEdit;
    QLineEdit *m_usernameEdit;
    QLineEdit *m_passwordEdit;
    QLineEdit *m_nicknameEdit;
    QLineEdit *m_emailEdit;
    QPushButton *m_loginButton;
    QPushButton *m_registerButton;
    QLabel *m_statusLabel;
};

#endif
