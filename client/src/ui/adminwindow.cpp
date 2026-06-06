#include "adminwindow.h"

#include <QByteArray>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTextEdit>
#include <QVBoxLayout>
#include "adminservice.h"

namespace {
QString zhAdmin(const char *hex)
{
    return QString::fromUtf8(QByteArray::fromHex(hex));
}
}

AdminWindow::AdminWindow(AdminService *adminService, QWidget *parent)
    : QDialog(parent),
      m_adminService(adminService),
      m_output(new QTextEdit(this)),
      m_userIdEdit(new QLineEdit(this))
{
    setWindowTitle(zhAdmin("e7aea1e79086e59198e99da2e69dbf"));
    resize(720, 520);

    QVBoxLayout *root = new QVBoxLayout(this);
    QHBoxLayout *buttons = new QHBoxLayout;
    QPushButton *usersButton = new QPushButton(zhAdmin("e794a8e688b7e58897e8a1a8"), this);
    QPushButton *onlineButton = new QPushButton(zhAdmin("e59ca8e7babfe794a8e688b7"), this);
    QPushButton *meetingButton = new QPushButton(zhAdmin("e6b4bbe8b783e4bc9ae8aeae"), this);
    QPushButton *statusButton = new QPushButton(zhAdmin("e7b3bbe7bb9fe78ab6e68081"), this);
    QPushButton *logsButton = new QPushButton(zhAdmin("e6938de4bd9ce697a5e5bf97"), this);
    QPushButton *blacklistButton = new QPushButton(zhAdmin("e68b89e9bb91"), this);
    QPushButton *unblacklistButton = new QPushButton(zhAdmin("e8a7a3e999a4e9bb91e5908d"), this);
    QPushButton *disableButton = new QPushButton(zhAdmin("e7a681e794a8"), this);
    QPushButton *enableButton = new QPushButton(zhAdmin("e590afe794a8"), this);
    QPushButton *kickButton = new QPushButton(zhAdmin("e8b8a2e4b88be7babf"), this);
    buttons->addWidget(usersButton);
    buttons->addWidget(onlineButton);
    buttons->addWidget(meetingButton);
    buttons->addWidget(statusButton);
    buttons->addWidget(logsButton);
    m_userIdEdit->setPlaceholderText(zhAdmin("e794a8e688b74944"));
    buttons->addWidget(m_userIdEdit);
    buttons->addWidget(blacklistButton);
    buttons->addWidget(unblacklistButton);
    buttons->addWidget(disableButton);
    buttons->addWidget(enableButton);
    buttons->addWidget(kickButton);
    buttons->addStretch();

    m_output->setReadOnly(true);
    root->addLayout(buttons);
    root->addWidget(m_output);

    connect(usersButton, SIGNAL(clicked()), this, SLOT(loadUsers()));
    connect(onlineButton, SIGNAL(clicked()), this, SLOT(loadOnlineUsers()));
    connect(meetingButton, SIGNAL(clicked()), this, SLOT(loadActiveMeetings()));
    connect(statusButton, SIGNAL(clicked()), this, SLOT(loadSystemStatus()));
    connect(logsButton, SIGNAL(clicked()), this, SLOT(loadOperationLogs()));
    connect(blacklistButton, SIGNAL(clicked()), this, SLOT(blacklistUser()));
    connect(unblacklistButton, SIGNAL(clicked()), this, SLOT(unblacklistUser()));
    connect(disableButton, SIGNAL(clicked()), this, SLOT(disableUser()));
    connect(enableButton, SIGNAL(clicked()), this, SLOT(enableUser()));
    connect(kickButton, SIGNAL(clicked()), this, SLOT(kickUser()));
    connect(m_adminService, SIGNAL(rawJsonLoaded(ApiError,QJsonObject)),
            this, SLOT(onRawJsonLoaded(ApiError,QJsonObject)));

    loadSystemStatus();
}

void AdminWindow::loadUsers()
{
    m_currentTitle = zhAdmin("e794a8e688b7e58897e8a1a8");
    m_adminService->listUsers();
}

void AdminWindow::loadOnlineUsers()
{
    m_currentTitle = zhAdmin("e59ca8e7babfe794a8e688b7");
    m_adminService->listOnlineUsers();
}

void AdminWindow::loadActiveMeetings()
{
    m_currentTitle = zhAdmin("e6b4bbe8b783e4bc9ae8aeae");
    m_adminService->listActiveMeetings();
}

void AdminWindow::loadSystemStatus()
{
    m_currentTitle = zhAdmin("e7b3bbe7bb9fe78ab6e68081");
    m_adminService->getSystemStatus();
}

void AdminWindow::loadOperationLogs()
{
    m_currentTitle = zhAdmin("e6938de4bd9ce697a5e5bf97");
    m_adminService->listOperationLogs();
}

static qint64 selectedAdminUserId(QLineEdit *edit)
{
    return edit ? edit->text().trimmed().toLongLong() : 0;
}

bool ensureSelectedAdminUserId(QLineEdit *edit, QWidget *parent)
{
    if (selectedAdminUserId(edit) > 0) {
        return true;
    }
    QMessageBox::warning(parent, zhAdmin("e68f90e7a4ba"),
                         zhAdmin("e8afb7e58588e8be93e585a5e69c89e69588e794a8e688b74944"));
    return false;
}

void AdminWindow::blacklistUser()
{
    if (!ensureSelectedAdminUserId(m_userIdEdit, this)) {
        return;
    }
    m_currentTitle = zhAdmin("e68b89e9bb91");
    m_adminService->blacklistUser(selectedAdminUserId(m_userIdEdit));
}

void AdminWindow::unblacklistUser()
{
    if (!ensureSelectedAdminUserId(m_userIdEdit, this)) {
        return;
    }
    m_currentTitle = zhAdmin("e8a7a3e999a4e9bb91e5908d");
    m_adminService->unblacklistUser(selectedAdminUserId(m_userIdEdit));
}

void AdminWindow::disableUser()
{
    if (!ensureSelectedAdminUserId(m_userIdEdit, this)) {
        return;
    }
    m_currentTitle = zhAdmin("e7a681e794a8");
    m_adminService->disableUser(selectedAdminUserId(m_userIdEdit));
}

void AdminWindow::enableUser()
{
    if (!ensureSelectedAdminUserId(m_userIdEdit, this)) {
        return;
    }
    m_currentTitle = zhAdmin("e590afe794a8");
    m_adminService->enableUser(selectedAdminUserId(m_userIdEdit));
}

void AdminWindow::kickUser()
{
    if (!ensureSelectedAdminUserId(m_userIdEdit, this)) {
        return;
    }
    m_currentTitle = zhAdmin("e8b8a2e4b88be7babf");
    m_adminService->kickUser(selectedAdminUserId(m_userIdEdit));
}
void AdminWindow::onRawJsonLoaded(const ApiError &error, const QJsonObject &data)
{
    if (!error.ok()) {
        m_output->setPlainText(error.message);
        return;
    }
    const QByteArray json = QJsonDocument(data).toJson(QJsonDocument::Indented);
    m_output->setPlainText(QStringLiteral("[%1]\n%2").arg(m_currentTitle, QString::fromUtf8(json)));
}
