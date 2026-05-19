#include "mainwindow.h"

#include <QAction>
#include <QByteArray>
#include <QDateTimeEdit>
#include <QCheckBox>
#include <QDebug>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include "adminservice.h"
#include "adminwindow.h"
#include "authservice.h"
#include "meetingservice.h"
#include "usersession.h"

namespace {
QString zh(const char *hex)
{
    return QString::fromUtf8(QByteArray::fromHex(hex));
}
}

MainWindow::MainWindow(UserSession *session,
                       AuthService *authService,
                       MeetingService *meetingService,
                       AdminService *adminService,
                       QWidget *parent)
    : QMainWindow(parent),
      m_session(session),
      m_authService(authService),
      m_meetingService(meetingService),
      m_adminService(adminService),
      m_waitingApprovalTimer(new QTimer(this)),
      m_adminWindow(0)
{
    setWindowTitle(QStringLiteral("VisionCloud Meet - Workspace"));
    resize(760, 520);

    QWidget *central = new QWidget(this);
    QVBoxLayout *root = new QVBoxLayout(central);

    m_userLabel = new QLabel(this);
    QAction *logoutAction = new QAction(zh("e98080e587bae799bbe5bd95"), this);
    menuBar()->addAction(logoutAction);
    connect(logoutAction, SIGNAL(triggered()), this, SLOT(onLogout()));

    const UserProfile user = m_session->user();
    m_userLabel->setText(zh("e5bd93e5898de794a8e688b7efbc9a25312028253229").arg(user.nickname, user.username));
    root->addWidget(m_userLabel);

    QGroupBox *createBox = new QGroupBox(zh("e5889be5bbbae4bc9ae8aeae"), this);
    QFormLayout *createForm = new QFormLayout(createBox);
    m_titleEdit = new QLineEdit(zh("e9a1b9e79baee591a8e4bc9a"), this);
    m_createPasswordEdit = new QLineEdit(this);
    m_waitingRoomCheck = new QCheckBox(zh("e5bc80e590afe7ad89e58099e5aea4"), this);
    QPushButton *createButton = new QPushButton(zh("e5889be5bbbae5b9b6e8bf9be585a5"), this);
    createForm->addRow(zh("e4bc9ae8aeaee4b8bbe9a298"), m_titleEdit);
    createForm->addRow(zh("e4bc9ae8aeaee5af86e7a081"), m_createPasswordEdit);
    createForm->addRow(QString(), m_waitingRoomCheck);
    createForm->addRow(QString(), createButton);

    QGroupBox *joinBox = new QGroupBox(zh("e58aa0e585a5e4bc9ae8aeae"), this);
    QFormLayout *joinForm = new QFormLayout(joinBox);
    m_joinNoEdit = new QLineEdit(this);
    m_joinPasswordEdit = new QLineEdit(this);
    QPushButton *joinButton = new QPushButton(zh("e58aa0e585a5"), this);
    joinForm->addRow(zh("e4bc9ae8aeaee58fb7"), m_joinNoEdit);
    joinForm->addRow(zh("e4bc9ae8aeaee5af86e7a081"), m_joinPasswordEdit);
    joinForm->addRow(QString(), joinButton);

    QHBoxLayout *top = new QHBoxLayout;
    top->addWidget(createBox);
    top->addWidget(joinBox);
    root->addLayout(top);

    QHBoxLayout *historyHeader = new QHBoxLayout;
    historyHeader->addWidget(new QLabel(zh("e4bc9ae8aeaee58e86e58fb2"), this));
    QPushButton *refreshButton = new QPushButton(zh("e588b7e696b0"), this);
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
    m_waitingApprovalTimer->setInterval(3000);
    connect(m_waitingApprovalTimer, SIGNAL(timeout()), this, SLOT(pollWaitingRoomApproval()));

    onRefreshHistory();
}

void MainWindow::onCreateMeeting()
{
    if (m_titleEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, zh("e68f90e7a4ba"), zh("e4bc9ae8aeaee4b8bbe9a298e4b88de883bde4b8bae7a9ba"));
        return;
    }
    m_meetingService->createMeeting(m_titleEdit->text().trimmed(),
                                    m_createPasswordEdit->text(),
                                    m_waitingRoomCheck->isChecked());
}

void MainWindow::onJoinMeeting()
{
    if (m_joinNoEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, zh("e68f90e7a4ba"), zh("e4bc9ae8aeaee58fb7e4b88de883bde4b8bae7a9ba"));
        return;
    }
    m_waitingApprovalTimer->stop();
    m_waitingMeetingNo = m_joinNoEdit->text().trimmed();
    m_waitingMeetingPassword = m_joinPasswordEdit->text();
    m_meetingService->joinMeeting(m_waitingMeetingNo, m_waitingMeetingPassword, true, true);
}

void MainWindow::onOpenAdminWindow()
{
    if (!m_adminWindow) {
        m_adminWindow = new AdminWindow(m_adminService, this);
    }
    m_adminWindow->show();
    m_adminWindow->raise();
}
void MainWindow::onRefreshHistory()
{
    m_meetingService->listMeetingHistory();
}

void MainWindow::onMeetingCreated(const ApiError &error, const MeetingDetail &meeting)
{
    if (!error.ok()) {
        QMessageBox::warning(this, zh("e5889be5bbbae5a4b1e8b4a5"), error.message);
        return;
    }
    if (meeting.summary.meetingNo.trimmed().isEmpty()) {
        QMessageBox::warning(this,
                             zh("e5889be5bbbae5a4b1e8b4a5"),
                             zh("e69c8de58aa1e7abafe6b2a1e69c89e8bf94e59b9ee4bc9ae8aeaee58fb7efbc8ce8afb7e9878de696b0e7bc96e8af91e5b9b6e590afe58aa8e69c8de58aa1e7abaf"));
        return;
    }
    qDebug() << "Created meeting id=" << meeting.summary.id
             << "meeting_no=" << meeting.summary.meetingNo;
    m_joinNoEdit->setText(meeting.summary.meetingNo);
    onRefreshHistory();
    m_waitingApprovalTimer->stop();
    m_waitingMeetingNo = meeting.summary.meetingNo;
    m_waitingMeetingPassword = m_createPasswordEdit->text();
    m_meetingService->joinMeeting(m_waitingMeetingNo, m_waitingMeetingPassword, true, true);
}

void MainWindow::onMeetingJoined(const ApiError &error, const JoinMeetingResult &result)
{
    if (!error.ok()) {
        if (m_waitingApprovalTimer->isActive()) {
            m_waitingApprovalTimer->stop();
            QMessageBox::warning(this, zh("e7ad89e58099e5aea4"), error.message);
            return;
        }
        QMessageBox::warning(this, zh("e58aa0e585a5e5a4b1e8b4a5"), error.message);
        return;
    }
    if (result.joinStatus == "waiting") {
        if (!m_waitingApprovalTimer->isActive()) {
            QMessageBox::information(this,
                                     zh("e7ad89e58099e5aea4"),
                                     zh("e5b7b2e8bf9be585a5e7ad89e58099e5aea4efbc8ce8afb7e7ad89e5be85e4b8bbe68c81e4babae5aea1e689b9e38082e689b9e58786e5908ee4bc9ae887aae58aa8e8bf9be585a5e4bc9ae8aeaee38082"));
            m_waitingApprovalTimer->start();
        }
        return;
    }
    m_waitingApprovalTimer->stop();
    emit openMeetingRequested(result);
}

void MainWindow::onHistoryLoaded(const ApiError &error, const QList<MeetingSummary> &meetings)
{
    m_historyList->clear();
    if (!error.ok()) {
        m_historyList->addItem(zh("e4bc9ae8aeaee58e86e58fb2e58aa0e8bdbde5a4b1e8b4a5efbc9a2531").arg(error.message));
        return;
    }
    for (int i = 0; i < meetings.size(); ++i) {
        const MeetingSummary meeting = meetings.at(i);
        m_historyList->addItem(zh("253120202325322020e68890e591983a2533")
                                   .arg(meeting.title)
                                   .arg(meeting.meetingNo)
                                   .arg(meeting.memberCount));
    }
}

void MainWindow::pollWaitingRoomApproval()
{
    if (m_waitingMeetingNo.trimmed().isEmpty()) {
        m_waitingApprovalTimer->stop();
        return;
    }
    m_meetingService->joinMeeting(m_waitingMeetingNo, m_waitingMeetingPassword, true, true);
}

void MainWindow::onLogout()
{
    m_waitingApprovalTimer->stop();
    m_authService->logout();
    close();
}
