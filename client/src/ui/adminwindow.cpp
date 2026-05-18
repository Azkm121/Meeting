#include "adminwindow.h"

#include <QByteArray>
#include <QHBoxLayout>
#include <QJsonDocument>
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
      m_output(new QTextEdit(this))
{
    setWindowTitle(zhAdmin("e7aea1e79086e59198e99da2e69dbf"));
    resize(720, 520);

    QVBoxLayout *root = new QVBoxLayout(this);
    QHBoxLayout *buttons = new QHBoxLayout;
    QPushButton *onlineButton = new QPushButton(zhAdmin("e59ca8e7babfe794a8e688b7"), this);
    QPushButton *meetingButton = new QPushButton(zhAdmin("e6b4bbe8b783e4bc9ae8aeae"), this);
    QPushButton *statusButton = new QPushButton(zhAdmin("e7b3bbe7bb9fe78ab6e68081"), this);
    QPushButton *logsButton = new QPushButton(zhAdmin("e6938de4bd9ce697a5e5bf97"), this);
    buttons->addWidget(onlineButton);
    buttons->addWidget(meetingButton);
    buttons->addWidget(statusButton);
    buttons->addWidget(logsButton);
    buttons->addStretch();

    m_output->setReadOnly(true);
    root->addLayout(buttons);
    root->addWidget(m_output);

    connect(onlineButton, SIGNAL(clicked()), this, SLOT(loadOnlineUsers()));
    connect(meetingButton, SIGNAL(clicked()), this, SLOT(loadActiveMeetings()));
    connect(statusButton, SIGNAL(clicked()), this, SLOT(loadSystemStatus()));
    connect(logsButton, SIGNAL(clicked()), this, SLOT(loadOperationLogs()));
    connect(m_adminService, SIGNAL(rawJsonLoaded(ApiError,QJsonObject)),
            this, SLOT(onRawJsonLoaded(ApiError,QJsonObject)));

    loadSystemStatus();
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
void AdminWindow::onRawJsonLoaded(const ApiError &error, const QJsonObject &data)
{
    if (!error.ok()) {
        m_output->setPlainText(error.message);
        return;
    }
    const QByteArray json = QJsonDocument(data).toJson(QJsonDocument::Indented);
    m_output->setPlainText(QStringLiteral("[%1]\n%2").arg(m_currentTitle, QString::fromUtf8(json)));
}
