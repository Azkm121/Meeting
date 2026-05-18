#include "mainwindow.h"

#include <QAction>
#include <QCheckBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QDebug>
#include <QVBoxLayout>
#include "authservice.h"
#include "meetingservice.h"
#include "usersession.h"

MainWindow::MainWindow(UserSession *session,
                       AuthService *authService,
                       MeetingService *meetingService,
                       QWidget *parent)
    : QMainWindow(parent),
      m_session(session),
      m_authService(authService),
      m_meetingService(meetingService)
{
    setWindowTitle(QStringLiteral("VisionCloud Meet - Workspace"));
    resize(760, 520);

    QWidget *central = new QWidget(this);
    QVBoxLayout *root = new QVBoxLayout(central);

    m_userLabel = new QLabel(this);
    QAction *logoutAction = new QAction(QStringLiteral("退出登录"), this);
    menuBar()->addAction(logoutAction);
    connect(logoutAction, SIGNAL(triggered()), this, SLOT(onLogout()));

    const UserProfile user = m_session->user();
    m_userLabel->setText(QStringLiteral("当前用户：%1 (%2)").arg(user.nickname, user.username));
    root->addWidget(m_userLabel);

    QGroupBox *createBox = new QGroupBox(QStringLiteral("创建会议"), this);
    QFormLayout *createForm = new QFormLayout(createBox);
    m_titleEdit = new QLineEdit(QStringLiteral("项目周会"), this);
    m_createPasswordEdit = new QLineEdit(this);
    m_waitingRoomCheck = new QCheckBox(QStringLiteral("开启等候室"), this);
    QPushButton *createButton = new QPushButton(QStringLiteral("创建并进入"), this);
    createForm->addRow(QStringLiteral("会议主题"), m_titleEdit);
    createForm->addRow(QStringLiteral("会议密码"), m_createPasswordEdit);
    createForm->addRow(QString(), m_waitingRoomCheck);
    createForm->addRow(QString(), createButton);

    QGroupBox *joinBox = new QGroupBox(QStringLiteral("加入会议"), this);
    QFormLayout *joinForm = new QFormLayout(joinBox);
    m_joinNoEdit = new QLineEdit(this);
    m_joinPasswordEdit = new QLineEdit(this);
    QPushButton *joinButton = new QPushButton(QStringLiteral("加入"), this);
    joinForm->addRow(QStringLiteral("会议号"), m_joinNoEdit);
    joinForm->addRow(QStringLiteral("会议密码"), m_joinPasswordEdit);
    joinForm->addRow(QString(), joinButton);

    QHBoxLayout *top = new QHBoxLayout;
    top->addWidget(createBox);
    top->addWidget(joinBox);
    root->addLayout(top);

    QHBoxLayout *historyHeader = new QHBoxLayout;
    historyHeader->addWidget(new QLabel(QStringLiteral("会议历史"), this));
    QPushButton *refreshButton = new QPushButton(QStringLiteral("刷新"), this);
    historyHeader->addStretch();
    historyHeader->addWidget(refreshButton);
    root->addLayout(historyHeader);

    m_historyList = new QListWidget(this);
    root->addWidget(m_historyList);

    setCentralWidget(central);

    connect(createButton, SIGNAL(clicked()), this, SLOT(onCreateMeeting()));
    connect(joinButton, SIGNAL(clicked()), this, SLOT(onJoinMeeting()));
    connect(refreshButton, SIGNAL(clicked()), this, SLOT(onRefreshHistory()));
    connect(m_meetingService, SIGNAL(meetingCreated(ApiError,MeetingDetail)),
            this, SLOT(onMeetingCreated(ApiError,MeetingDetail)));
    connect(m_meetingService, SIGNAL(meetingJoined(ApiError,JoinMeetingResult)),
            this, SLOT(onMeetingJoined(ApiError,JoinMeetingResult)));
    connect(m_meetingService, SIGNAL(historyLoaded(ApiError,QList<MeetingSummary>)),
            this, SLOT(onHistoryLoaded(ApiError,QList<MeetingSummary>)));

    onRefreshHistory();
}

void MainWindow::onCreateMeeting()
{
    if (m_titleEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("会议主题不能为空"));
        return;
    }
    m_meetingService->createMeeting(m_titleEdit->text().trimmed(),
                                    m_createPasswordEdit->text(),
                                    m_waitingRoomCheck->isChecked());
}

void MainWindow::onJoinMeeting()
{
    if (m_joinNoEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("会议号不能为空"));
        return;
    }
    m_meetingService->joinMeeting(m_joinNoEdit->text().trimmed(),
                                  m_joinPasswordEdit->text(),
                                  true,
                                  true);
}

void MainWindow::onRefreshHistory()
{
    m_meetingService->listMeetingHistory();
}

void MainWindow::onMeetingCreated(const ApiError &error, const MeetingDetail &meeting)
{
    if (!error.ok()) {
        QMessageBox::warning(this, QStringLiteral("创建失败"), error.message);
        return;
    }
    if (meeting.summary.meetingNo.trimmed().isEmpty()) {
        QMessageBox::warning(this,
                             QStringLiteral("Create failed"),
                             QStringLiteral("Server created the meeting but did not return meeting_no. Please rebuild and restart the server."));
        return;
    }
    qDebug() << "Created meeting id=" << meeting.summary.id
             << "meeting_no=" << meeting.summary.meetingNo;
    m_joinNoEdit->setText(meeting.summary.meetingNo);
    m_meetingService->joinMeeting(meeting.summary.meetingNo, m_createPasswordEdit->text(), true, true);
}

void MainWindow::onMeetingJoined(const ApiError &error, const JoinMeetingResult &result)
{
    if (!error.ok()) {
        QMessageBox::warning(this, QStringLiteral("加入失败"), error.message);
        return;
    }
    if (result.joinStatus == "waiting") {
        QMessageBox::information(this, QStringLiteral("等候室"), QStringLiteral("已进入等候室，请等待主持人审批"));
        return;
    }
    emit openMeetingRequested(result);
}

void MainWindow::onHistoryLoaded(const ApiError &error, const QList<MeetingSummary> &meetings)
{
    m_historyList->clear();
    if (!error.ok()) {
        m_historyList->addItem(QStringLiteral("会议历史加载失败：%1").arg(error.message));
        return;
    }
    for (int i = 0; i < meetings.size(); ++i) {
        const MeetingSummary meeting = meetings.at(i);
        m_historyList->addItem(QStringLiteral("%1  #%2  成员:%3")
                                   .arg(meeting.title)
                                   .arg(meeting.meetingNo)
                                   .arg(meeting.memberCount));
    }
}

void MainWindow::onLogout()
{
    m_authService->logout();
    close();
}
