#include "loginwindow.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>
#include "authservice.h"

LoginWindow::LoginWindow(AuthService *authService, QWidget *parent)
    : QWidget(parent),
      m_authService(authService)
{
    setWindowTitle(QStringLiteral("VisionCloud Meet - Login"));
    resize(420, 300);

    m_serverEdit = new QLineEdit(QStringLiteral("http://172.29.66.186:8080/api/v1"), this);
    m_usernameEdit = new QLineEdit(this);
    m_passwordEdit = new QLineEdit(this);
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_nicknameEdit = new QLineEdit(this);
    m_emailEdit = new QLineEdit(this);
    m_loginButton = new QPushButton(QStringLiteral("登录"), this);
    m_registerButton = new QPushButton(QStringLiteral("注册"), this);
    m_statusLabel = new QLabel(QStringLiteral("请输入账号信息"), this);

    QFormLayout *form = new QFormLayout;
    form->addRow(QStringLiteral("服务地址"), m_serverEdit);
    form->addRow(QStringLiteral("账号"), m_usernameEdit);
    form->addRow(QStringLiteral("密码"), m_passwordEdit);
    form->addRow(QStringLiteral("昵称"), m_nicknameEdit);
    form->addRow(QStringLiteral("邮箱"), m_emailEdit);

    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(m_registerButton);
    buttons->addWidget(m_loginButton);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(QStringLiteral("VisionCloud Meeting System"), this));
    layout->addLayout(form);
    layout->addWidget(m_statusLabel);
    layout->addLayout(buttons);

    connect(m_loginButton, SIGNAL(clicked()), this, SLOT(onLoginClicked()));
    connect(m_registerButton, SIGNAL(clicked()), this, SLOT(onRegisterClicked()));
    connect(m_authService, SIGNAL(loginFinished(ApiError,ServerEndpoint)),
            this, SLOT(onLoginFinished(ApiError,ServerEndpoint)));
    connect(m_authService, SIGNAL(registerFinished(ApiError,UserProfile)),
            this, SLOT(onRegisterFinished(ApiError,UserProfile)));
}

void LoginWindow::onLoginClicked()
{
    if (m_usernameEdit->text().trimmed().isEmpty() || m_passwordEdit->text().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("账号和密码不能为空"));
        return;
    }
    emit apiBaseUrlChanged(QUrl(m_serverEdit->text().trimmed()));
    setBusy(true);
    m_authService->login(m_usernameEdit->text().trimmed(),
                         m_passwordEdit->text(),
                         QStringLiteral("qt-client"));
}

void LoginWindow::onRegisterClicked()
{
    if (m_usernameEdit->text().trimmed().isEmpty()
        || m_passwordEdit->text().isEmpty()
        || m_nicknameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("注册需要账号、密码和昵称"));
        return;
    }
    emit apiBaseUrlChanged(QUrl(m_serverEdit->text().trimmed()));
    setBusy(true);
    m_authService->registerUser(m_usernameEdit->text().trimmed(),
                                m_passwordEdit->text(),
                                m_nicknameEdit->text().trimmed(),
                                m_emailEdit->text().trimmed());
}

void LoginWindow::onLoginFinished(const ApiError &error, const ServerEndpoint &signalingServer)
{
    setBusy(false);
    if (!error.ok()) {
        m_statusLabel->setText(QStringLiteral("登录失败：%1").arg(error.message));
        return;
    }
    emit loginSucceeded(signalingServer);
}

void LoginWindow::onRegisterFinished(const ApiError &error, const UserProfile &user)
{
    setBusy(false);
    if (!error.ok()) {
        m_statusLabel->setText(QStringLiteral("注册失败：%1").arg(error.message));
        return;
    }
    m_statusLabel->setText(QStringLiteral("注册成功：%1，可直接登录").arg(user.nickname));
}

void LoginWindow::setBusy(bool busy)
{
    m_loginButton->setEnabled(!busy);
    m_registerButton->setEnabled(!busy);
    m_statusLabel->setText(busy ? QStringLiteral("请求中...") : QStringLiteral("就绪"));
}
