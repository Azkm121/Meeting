#include "meetingwindow.h"

#include <QByteArray>
#include <QCameraViewfinder>
#include <QCloseEvent>
#include <QFileDialog>
#include <QFile>
#include <QNetworkReply>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPixmap>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QResizeEvent>
#include <QSplitter>
#include <QStringList>
#include <QTabWidget>
#include <QTextEdit>
#include <QTimer>
#include <QVBoxLayout>
#include "chatservice.h"
#include "clientmonitorservice.h"
#include "fileservice.h"
#include "mediaclient.h"
#include "memberservice.h"
#include "meetingservice.h"
#include "minutesservice.h"
#include "signalingclient.h"
#include "usersession.h"
#include "voteservice.h"

namespace {
QString zh(const char *hex)
{
    return QString::fromUtf8(QByteArray::fromHex(hex));
}

QString meetingWindowStyle()
{
    return QStringLiteral(
        "QMainWindow{background:#eef2f7;}"
        "QWidget#meetingRoot{background:#eef2f7;}"
        "QWidget#sideBar{background:#162033;border-right:1px solid #0f172a;}"
        "QLabel#brandTitle{color:#ffffff;font-family:'Microsoft YaHei','SimHei','Segoe UI';font-size:19px;font-weight:700;}"
        "QLabel#brandSubTitle{color:#9fb0c9;font-family:'Microsoft YaHei','SimHei','Segoe UI';font-size:12px;}"
        "QPushButton#navButton{background:transparent;color:#cbd5e1;border:0;text-align:left;padding:10px 14px;border-radius:6px;font-size:14px;}"
        "QPushButton#navButton:hover{background:#22304a;color:#ffffff;}"
        "QPushButton#navButtonChecked{background:#2563eb;color:#ffffff;border:0;text-align:left;padding:10px 14px;border-radius:6px;font-size:14px;font-weight:600;}"
        "QWidget#topBar{background:#ffffff;border-bottom:1px solid #d8dee8;}"
        "QLabel#meetingTitle{color:#111827;font-size:18px;font-weight:700;}"
        "QLabel#meetingMeta{color:#64748b;font-size:12px;}"
        "QWidget#videoPanel,QWidget#remotePanel,QWidget#sharePanel,QWidget#rightPanel{background:#ffffff;border:1px solid #d8dee8;border-radius:8px;}"
        "QLabel#sectionTitle{color:#111827;font-size:14px;font-weight:700;}"
        "QLabel#sectionMeta{color:#64748b;font-size:12px;}"
        "QCameraViewfinder{background:#111827;border:0;border-radius:6px;}"
        "QTabWidget::pane{border:0;background:#ffffff;}"
        "QTabBar::tab{background:#eef2f7;color:#475569;padding:9px 12px;border-top-left-radius:6px;border-top-right-radius:6px;margin-right:2px;}"
        "QTabBar::tab:selected{background:#2563eb;color:#ffffff;}"
        "QListWidget,QTextEdit,QLineEdit{background:#f8fafc;border:1px solid #d8dee8;border-radius:6px;padding:6px;color:#111827;}"
        "QPushButton{background:#ffffff;color:#1f2937;border:1px solid #cbd5e1;border-radius:6px;padding:8px 12px;}"
        "QPushButton:hover{background:#f1f5f9;}"
        "QPushButton:disabled{color:#94a3b8;background:#f8fafc;}"
        "QPushButton#primaryButton{background:#2563eb;color:#ffffff;border:1px solid #2563eb;font-weight:600;}"
        "QPushButton#dangerButton{background:#dc2626;color:#ffffff;border:1px solid #dc2626;font-weight:600;}"
        "QPushButton#mediaButton{background:#1f2937;color:#ffffff;border:1px solid #1f2937;font-weight:600;}"
        "QSplitter::handle{background:#eef2f7;}");
}

QPushButton *navButton(const QString &text, QWidget *parent, bool checked = false)
{
    QPushButton *button = new QPushButton(text, parent);
    button->setObjectName(checked ? QStringLiteral("navButtonChecked") : QStringLiteral("navButton"));
    button->setMinimumHeight(38);
    return button;
}

QLabel *sectionTitle(const QString &text, QWidget *parent)
{
    QLabel *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("sectionTitle"));
    return label;
}
}

MeetingWindow::MeetingWindow(const JoinMeetingResult &joinResult,
                             UserSession *session,
                             MeetingService *meetingService,
                             MemberService *memberService,
                             ChatService *chatService,
                             FileService *fileService,
                             VoteService *voteService,
                             MinutesService *minutesService,
                             ClientMonitorService *monitorService,
                             SignalingClient *signalingClient,
                             MediaClient *mediaClient,
                             QWidget *parent)
    : QMainWindow(parent),
      m_joinResult(joinResult),
      m_session(session),
      m_meetingService(meetingService),
      m_memberService(memberService),
      m_chatService(chatService),
      m_fileService(fileService),
      m_voteService(voteService),
      m_minutesService(minutesService),
      m_monitorService(monitorService),
      m_signalingClient(signalingClient),
      m_mediaClient(mediaClient),
      m_titleLabel(0),
      m_mediaStatusLabel(0),
      m_audioButton(0),
      m_videoButton(0),
      m_screenShareButton(0),
      m_navMeetingCenterButton(0),
      m_navCollaborationButton(0),
      m_navMemberButton(0),
      m_navFileButton(0),
      m_navMinutesButton(0),
      m_navSettingsButton(0),
      m_workbenchTabs(0),
      m_memberList(0),
      m_waitingList(0),
      m_chatView(0),
      m_chatEdit(0),
      m_minutesEdit(0),
      m_conclusionEdit(0),
      m_fileList(0),
      m_voteList(0),
      m_todoList(0),
      m_voteTitleEdit(0),
      m_voteOptionsEdit(0),
      m_todoTitleEdit(0),
      m_videoViewfinder(0),
      m_remoteVideoGridWidget(0),
      m_remoteVideoGrid(0),
      m_screenShareLabel(0),
      m_monitorTimer(0)
{
    setWindowTitle(QStringLiteral("VisionCloud Meet"));
    resize(1320, 820);
    setMinimumSize(1180, 720);
    setStyleSheet(meetingWindowStyle());

    QWidget *central = new QWidget(this);
    central->setObjectName(QStringLiteral("meetingRoot"));
    QHBoxLayout *root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    QWidget *sideBar = new QWidget(this);
    sideBar->setObjectName(QStringLiteral("sideBar"));
    sideBar->setFixedWidth(176);
    QVBoxLayout *sideLayout = new QVBoxLayout(sideBar);
    sideLayout->setContentsMargins(18, 20, 18, 18);
    sideLayout->setSpacing(10);
    QLabel *brandTitle = new QLabel(zh("e8a786e4ba91e4bc9a"), this);
    brandTitle->setObjectName(QStringLiteral("brandTitle"));
    brandTitle->setWordWrap(false);
    brandTitle->setMinimumWidth(140);
    QLabel *brandSubTitle = new QLabel(zh("e4bc81e4b89ae58d8fe4bd9ce4bc9ae8aeae"), this);
    brandSubTitle->setObjectName(QStringLiteral("brandSubTitle"));
    sideLayout->addWidget(brandTitle);
    sideLayout->addWidget(brandSubTitle);
    sideLayout->addSpacing(16);
    m_navMeetingCenterButton = navButton(zh("e4bc9ae8aeaee4b8ade5bf83"), this, true);
    m_navCollaborationButton = navButton(zh("e58d8fe4bd9ce99da2e69dbf"), this);
    m_navMemberButton = navButton(zh("e68890e59198e7aea1e68ea7"), this);
    m_navFileButton = navButton(zh("e8b584e69699e5be85e58a9e"), this);
    m_navMinutesButton = navButton(zh("e4bc9ae8aeaee7baaae8a681"), this);
    sideLayout->addWidget(m_navMeetingCenterButton);
    sideLayout->addWidget(m_navCollaborationButton);
    sideLayout->addWidget(m_navMemberButton);
    sideLayout->addWidget(m_navFileButton);
    sideLayout->addWidget(m_navMinutesButton);
    sideLayout->addStretch();
    m_navSettingsButton = navButton(zh("e7b3bbe7bb9fe8aebee7bdae"), this);
    sideLayout->addWidget(m_navSettingsButton);
    root->addWidget(sideBar);

    QWidget *workspace = new QWidget(this);
    QVBoxLayout *workspaceLayout = new QVBoxLayout(workspace);
    workspaceLayout->setContentsMargins(18, 16, 18, 16);
    workspaceLayout->setSpacing(14);

    QWidget *topBar = new QWidget(this);
    topBar->setObjectName(QStringLiteral("topBar"));
    QHBoxLayout *topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(16, 10, 16, 10);
    QVBoxLayout *titleBlock = new QVBoxLayout;
    titleBlock->setSpacing(2);
    m_titleLabel = new QLabel(m_joinResult.meeting.summary.title, this);
    m_titleLabel->setObjectName(QStringLiteral("meetingTitle"));
    QLabel *meetingMetaLabel = new QLabel(QStringLiteral("%1%2    %3    %4")
                                              .arg(zh("e4bc9ae8aeaee58fb7efbc9a"),
                                                   m_joinResult.meeting.summary.meetingNo,
                                                   zh("e8bf9be8a18ce4b8ad"),
                                                   zh("e7bd91e7bb9ce8b4a8e9878fefbc9ae889afe5a5bd")),
                                          this);
    meetingMetaLabel->setObjectName(QStringLiteral("meetingMeta"));
    titleBlock->addWidget(m_titleLabel);
    titleBlock->addWidget(meetingMetaLabel);
    topLayout->addLayout(titleBlock);
    topLayout->addStretch();
    QLabel *roleLabel = new QLabel(QStringLiteral("%1: %2")
                                       .arg(zh("e4b8bbe68c81e4baba"),
                                            m_joinResult.selfMember.role),
                                   this);
    roleLabel->setObjectName(QStringLiteral("meetingMeta"));
    topLayout->addWidget(roleLabel);
    workspaceLayout->addWidget(topBar);

    QSplitter *splitter = new QSplitter(this);
    QSplitter *videoSplitter = new QSplitter(Qt::Horizontal, this);
    QWidget *videoArea = new QWidget(this);
    QVBoxLayout *videoAreaLayout = new QVBoxLayout(videoArea);
    videoAreaLayout->setContentsMargins(0, 0, 0, 0);
    videoAreaLayout->setSpacing(12);
    QWidget *mainVideoColumn = new QWidget(this);
    QVBoxLayout *mainVideoLayout = new QVBoxLayout(mainVideoColumn);
    mainVideoLayout->setContentsMargins(0, 0, 0, 0);
    mainVideoLayout->setSpacing(12);
    QWidget *sideVideoColumn = new QWidget(this);
    QVBoxLayout *sideVideoLayout = new QVBoxLayout(sideVideoColumn);
    sideVideoLayout->setContentsMargins(0, 0, 0, 0);
    sideVideoLayout->setSpacing(12);

    QWidget *videoPanel = new QWidget(this);
    videoPanel->setObjectName(QStringLiteral("videoPanel"));
    QVBoxLayout *videoPanelLayout = new QVBoxLayout(videoPanel);
    videoPanelLayout->setContentsMargins(8, 8, 8, 8);
    videoPanelLayout->setSpacing(6);
    videoPanelLayout->addWidget(sectionTitle(zh("e69cace59cb0e8a786e9a291"), this));
    m_videoViewfinder = new QCameraViewfinder(this);
    m_videoViewfinder->setMinimumSize(720, 520);
    m_videoViewfinder->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_videoViewfinder->setAspectRatioMode(Qt::IgnoreAspectRatio);
    videoPanelLayout->addWidget(m_videoViewfinder, 1);
    mainVideoLayout->addWidget(videoPanel, 1);

    QWidget *remotePanel = new QWidget(this);
    remotePanel->setObjectName(QStringLiteral("remotePanel"));
    QVBoxLayout *remotePanelLayout = new QVBoxLayout(remotePanel);
    remotePanelLayout->setContentsMargins(12, 12, 12, 12);
    remotePanelLayout->setSpacing(8);
    remotePanelLayout->addWidget(sectionTitle(zh("e8bf9ce7abafe8a786e9a291e5aeabe6a0bc"), this));
    m_remoteVideoGridWidget = new QWidget(this);
    m_remoteVideoGridWidget->setMinimumSize(320, 190);
    m_remoteVideoGridWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_remoteVideoGridWidget->setStyleSheet(QStringLiteral("background:#0b1120;border-radius:6px;"));
    m_remoteVideoGrid = new QGridLayout(m_remoteVideoGridWidget);
    m_remoteVideoGrid->setContentsMargins(8, 8, 8, 8);
    m_remoteVideoGrid->setSpacing(8);
    QLabel *emptyRemoteVideoLabel = ensureRemoteVideoTile(0);
    emptyRemoteVideoLabel->setText(zh("e8bf9ce7a88be8a786e9a291e7ad89e5be85e4b8ad"));
    remotePanelLayout->addWidget(m_remoteVideoGridWidget, 1);
    sideVideoLayout->addWidget(remotePanel, 1);

    QWidget *sharePanel = new QWidget(this);
    sharePanel->setObjectName(QStringLiteral("sharePanel"));
    QVBoxLayout *sharePanelLayout = new QVBoxLayout(sharePanel);
    sharePanelLayout->setContentsMargins(12, 12, 12, 12);
    sharePanelLayout->setSpacing(8);
    sharePanelLayout->addWidget(sectionTitle(zh("e5b18fe5b995e585b1e4baab"), this));
    m_screenShareLabel = new QLabel(zh("e5b18fe5b995e585b1e4baabe7ad89e5be85e4b8ad"), this);
    m_screenShareLabel->setMinimumSize(320, 190);
    m_screenShareLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_screenShareLabel->setAlignment(Qt::AlignCenter);
    m_screenShareLabel->setStyleSheet(QStringLiteral("background:#0f172a;color:#d1d5db;border-radius:6px;"));
    sharePanelLayout->addWidget(m_screenShareLabel, 1);
    sideVideoLayout->addWidget(sharePanel, 1);

    videoSplitter->addWidget(mainVideoColumn);
    videoSplitter->addWidget(sideVideoColumn);
    videoSplitter->setStretchFactor(0, 3);
    videoSplitter->setStretchFactor(1, 1);
    videoSplitter->setSizes(QList<int>() << 820 << 360);
    videoAreaLayout->addWidget(videoSplitter, 1);

    m_mediaStatusLabel = new QLabel(zh("e5aa92e4bd93e78ab6e68081efbc9ae5889de5a78be58c96e4b8ad"), this);
    m_mediaStatusLabel->setObjectName(QStringLiteral("sectionMeta"));
    videoAreaLayout->addWidget(m_mediaStatusLabel);

    QHBoxLayout *controls = new QHBoxLayout;
    controls->setSpacing(8);
    m_audioButton = new QPushButton(this);
    m_videoButton = new QPushButton(this);
    m_screenShareButton = new QPushButton(this);
    m_audioButton->setObjectName(QStringLiteral("mediaButton"));
    m_videoButton->setObjectName(QStringLiteral("mediaButton"));
    m_screenShareButton->setObjectName(QStringLiteral("mediaButton"));
    updateMediaButtons();
    QPushButton *muteAllButton = new QPushButton(zh("e585a8e59198e99d99e99fb3"), this);
    QPushButton *lockButton = new QPushButton(zh("e99481e5ae9ae4bc9ae8aeae"), this);
    QPushButton *endButton = new QPushButton(zh("e7bb93e69d9fe4bc9ae8aeae"), this);
    endButton->setObjectName(QStringLiteral("dangerButton"));
    controls->addWidget(m_audioButton);
    controls->addWidget(m_videoButton);
    controls->addWidget(m_screenShareButton);
    controls->addWidget(muteAllButton);
    controls->addWidget(lockButton);
    controls->addStretch();
    controls->addWidget(endButton);
    videoAreaLayout->addLayout(controls);

    QWidget *rightPanel = new QWidget(this);
    rightPanel->setObjectName(QStringLiteral("rightPanel"));
    QVBoxLayout *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(12, 12, 12, 12);
    rightLayout->setSpacing(10);
    rightLayout->addWidget(sectionTitle(zh("e58d8fe4bd9ce5b7a5e4bd9ce58fb0"), this));

    m_workbenchTabs = new QTabWidget(this);
    QWidget *memberTab = new QWidget(this);
    QVBoxLayout *memberLayout = new QVBoxLayout(memberTab);
    m_memberList = new QListWidget(this);
    QPushButton *refreshMembersButton = new QPushButton(zh("e588b7e696b0e68890e59198"), this);
    refreshMembersButton->setObjectName(QStringLiteral("primaryButton"));
    memberLayout->addWidget(m_memberList);
    memberLayout->addWidget(refreshMembersButton);
    memberLayout->addWidget(new QLabel(zh("e7ad89e58099e5aea4"), this));
    m_waitingList = new QListWidget(this);
    QPushButton *refreshWaitingButton = new QPushButton(zh("e588b7e696b0e7ad89e58099e5aea4"), this);
    QPushButton *approveWaitingButton = new QPushButton(zh("e689b9e58786e585a5e4bc9a"), this);
    QPushButton *rejectWaitingButton = new QPushButton(zh("e68b92e7bb9de585a5e4bc9a"), this);
    approveWaitingButton->setObjectName(QStringLiteral("primaryButton"));
    refreshWaitingButton->setEnabled(isHostLike());
    approveWaitingButton->setEnabled(isHostLike());
    rejectWaitingButton->setEnabled(isHostLike());
    memberLayout->addWidget(m_waitingList);
    memberLayout->addWidget(refreshWaitingButton);
    memberLayout->addWidget(approveWaitingButton);
    memberLayout->addWidget(rejectWaitingButton);
    m_workbenchTabs->addTab(memberTab, zh("e68890e59198"));

    QWidget *chatTab = new QWidget(this);
    QVBoxLayout *chatLayout = new QVBoxLayout(chatTab);
    m_chatView = new QTextEdit(this);
    m_chatView->setReadOnly(true);
    m_chatEdit = new QLineEdit(this);
    QPushButton *sendButton = new QPushButton(zh("e58f91e98081"), this);
    sendButton->setObjectName(QStringLiteral("primaryButton"));
    QHBoxLayout *chatInput = new QHBoxLayout;
    chatInput->addWidget(m_chatEdit);
    chatInput->addWidget(sendButton);
    chatLayout->addWidget(m_chatView);
    chatLayout->addLayout(chatInput);
    m_workbenchTabs->addTab(chatTab, zh("e8818ae5a4a9"));

    QWidget *minutesTab = new QWidget(this);
    QVBoxLayout *minutesLayout = new QVBoxLayout(minutesTab);
    m_minutesEdit = new QTextEdit(this);
    m_conclusionEdit = new QTextEdit(this);
    QPushButton *saveMinutesButton = new QPushButton(zh("e4bf9de5ad98e7baaae8a681"), this);
    QPushButton *exportMinutesButton = new QPushButton(zh("e5afbce587bae7baaae8a681"), this);
    saveMinutesButton->setObjectName(QStringLiteral("primaryButton"));
    minutesLayout->addWidget(new QLabel(zh("e4bc9ae8aeaee69198e8a681"), this));
    minutesLayout->addWidget(m_minutesEdit);
    minutesLayout->addWidget(new QLabel(zh("e4bc9ae8aeaee7bb93e8aeba"), this));
    minutesLayout->addWidget(m_conclusionEdit);
    minutesLayout->addWidget(saveMinutesButton);
    minutesLayout->addWidget(exportMinutesButton);
    m_workbenchTabs->addTab(minutesTab, zh("e7baaae8a681"));

    QWidget *moreTab = new QWidget(this);
    QVBoxLayout *moreLayout = new QVBoxLayout(moreTab);

    moreLayout->addWidget(new QLabel(zh("e69687e4bbb6"), this));
    m_fileList = new QListWidget(this);
    QHBoxLayout *fileButtons = new QHBoxLayout;
    QPushButton *refreshFilesButton = new QPushButton(zh("e588b7e696b0"), this);
    QPushButton *uploadFileButton = new QPushButton(zh("e4b88ae4bca0e69687e4bbb6"), this);
    QPushButton *downloadFileButton = new QPushButton(zh("e4b88be8bdbde69687e4bbb6"), this);
    uploadFileButton->setObjectName(QStringLiteral("primaryButton"));
    fileButtons->addWidget(refreshFilesButton);
    fileButtons->addWidget(uploadFileButton);
    fileButtons->addWidget(downloadFileButton);
    moreLayout->addWidget(m_fileList);
    moreLayout->addLayout(fileButtons);

    moreLayout->addWidget(new QLabel(zh("e68a95e7a5a8"), this));
    m_voteList = new QListWidget(this);
    m_voteTitleEdit = new QLineEdit(this);
    m_voteTitleEdit->setPlaceholderText(zh("e68a95e7a5a8e6a087e9a298"));
    m_voteOptionsEdit = new QLineEdit(this);
    m_voteOptionsEdit->setPlaceholderText(zh("e98089e9a1b9efbc8ce794a8e58886e58fb7e58886e99a94"));
    QHBoxLayout *voteButtons = new QHBoxLayout;
    QPushButton *refreshVotesButton = new QPushButton(zh("e588b7e696b0"), this);
    QPushButton *createVoteButton = new QPushButton(zh("e5889be5bbbae68a95e7a5a8"), this);
    QPushButton *submitVoteButton = new QPushButton(zh("e68f90e4baa4e7acace4b880e9a1b9"), this);
    createVoteButton->setObjectName(QStringLiteral("primaryButton"));
    voteButtons->addWidget(refreshVotesButton);
    voteButtons->addWidget(createVoteButton);
    voteButtons->addWidget(submitVoteButton);
    moreLayout->addWidget(m_voteList);
    moreLayout->addWidget(m_voteTitleEdit);
    moreLayout->addWidget(m_voteOptionsEdit);
    moreLayout->addLayout(voteButtons);

    moreLayout->addWidget(new QLabel(zh("e5be85e58a9e"), this));
    m_todoList = new QListWidget(this);
    m_todoTitleEdit = new QLineEdit(this);
    m_todoTitleEdit->setPlaceholderText(zh("e5be85e58a9ee58685e5aeb9"));
    QHBoxLayout *todoButtons = new QHBoxLayout;
    QPushButton *refreshTodosButton = new QPushButton(zh("e588b7e696b0"), this);
    QPushButton *createTodoButton = new QPushButton(zh("e5889be5bbbae5be85e58a9e"), this);
    createTodoButton->setObjectName(QStringLiteral("primaryButton"));
    todoButtons->addWidget(refreshTodosButton);
    todoButtons->addWidget(createTodoButton);
    moreLayout->addWidget(m_todoList);
    moreLayout->addWidget(m_todoTitleEdit);
    moreLayout->addLayout(todoButtons);
    m_workbenchTabs->addTab(moreTab, zh("e58d8fe4bd9c"));

    rightLayout->addWidget(m_workbenchTabs, 1);
    splitter->addWidget(videoArea);
    splitter->addWidget(rightPanel);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 1);
    workspaceLayout->addWidget(splitter, 1);
    root->addWidget(workspace, 1);
    setCentralWidget(central);

    muteAllButton->setEnabled(isHostLike());
    lockButton->setEnabled(isHostLike());
    endButton->setEnabled(isHostLike());

    connect(m_navMeetingCenterButton, SIGNAL(clicked()), this, SLOT(showMeetingCenter()));
    connect(m_navCollaborationButton, SIGNAL(clicked()), this, SLOT(showCollaborationPanel()));
    connect(m_navMemberButton, SIGNAL(clicked()), this, SLOT(showMemberPanel()));
    connect(m_navFileButton, SIGNAL(clicked()), this, SLOT(showFilePanel()));
    connect(m_navMinutesButton, SIGNAL(clicked()), this, SLOT(showMinutesPanel()));
    connect(m_navSettingsButton, SIGNAL(clicked()), this, SLOT(showSystemSettings()));
    connect(refreshMembersButton, SIGNAL(clicked()), this, SLOT(refreshMembers()));
    connect(refreshWaitingButton, SIGNAL(clicked()), this, SLOT(refreshWaitingRoom()));
    connect(approveWaitingButton, SIGNAL(clicked()), this, SLOT(approveSelectedWaitingMember()));
    connect(rejectWaitingButton, SIGNAL(clicked()), this, SLOT(rejectSelectedWaitingMember()));
    connect(sendButton, SIGNAL(clicked()), this, SLOT(sendChat()));
    connect(m_chatEdit, SIGNAL(returnPressed()), this, SLOT(sendChat()));
    connect(m_audioButton, SIGNAL(clicked()), this, SLOT(toggleAudio()));
    connect(m_videoButton, SIGNAL(clicked()), this, SLOT(toggleVideo()));
    connect(m_screenShareButton, SIGNAL(clicked()), this, SLOT(toggleScreenShare()));
    connect(muteAllButton, SIGNAL(clicked()), this, SLOT(muteAll()));
    connect(lockButton, SIGNAL(clicked()), this, SLOT(lockMeeting()));
    connect(endButton, SIGNAL(clicked()), this, SLOT(endMeeting()));
    connect(saveMinutesButton, SIGNAL(clicked()), this, SLOT(saveMinutes()));
    connect(exportMinutesButton, SIGNAL(clicked()), this, SLOT(exportMinutes()));
    connect(refreshFilesButton, SIGNAL(clicked()), this, SLOT(refreshFiles()));
    connect(uploadFileButton, SIGNAL(clicked()), this, SLOT(uploadFile()));
    connect(downloadFileButton, SIGNAL(clicked()), this, SLOT(downloadSelectedFile()));
    connect(refreshVotesButton, SIGNAL(clicked()), this, SLOT(refreshVotes()));
    connect(createVoteButton, SIGNAL(clicked()), this, SLOT(createVote()));
    connect(submitVoteButton, SIGNAL(clicked()), this, SLOT(submitFirstVoteOption()));
    connect(refreshTodosButton, SIGNAL(clicked()), this, SLOT(refreshTodos()));
    connect(createTodoButton, SIGNAL(clicked()), this, SLOT(createTodo()));

    connect(m_memberService, SIGNAL(membersLoaded(ApiError,QList<MeetingMember>)),
            this, SLOT(onMembersLoaded(ApiError,QList<MeetingMember>)));
    connect(m_chatService, SIGNAL(messagesLoaded(ApiError,QList<ChatMessage>)),
            this, SLOT(onMessagesLoaded(ApiError,QList<ChatMessage>)));
    connect(m_memberService, SIGNAL(waitingRoomLoaded(ApiError,QList<MeetingMember>)),
            this, SLOT(onWaitingRoomLoaded(ApiError,QList<MeetingMember>)));
    connect(m_memberService, SIGNAL(operationFinished(ApiError)),
            this, SLOT(onMemberOperationFinished(ApiError)));
    connect(m_chatService, SIGNAL(messageSent(ApiError,ChatMessage)),
            this, SLOT(onMessageSent(ApiError,ChatMessage)));
    connect(m_signalingClient, SIGNAL(eventReceived(QString,QJsonObject)),
            this, SLOT(onSignalEvent(QString,QJsonObject)));
    connect(m_mediaClient, SIGNAL(statusMessage(QString)),
            this, SLOT(onMediaStatus(QString)));
    connect(m_mediaClient, SIGNAL(remoteVideoFrameReceived(qint64,QImage,bool)),
            this, SLOT(onRemoteVideoFrame(qint64,QImage,bool)));
    connect(m_fileService, SIGNAL(filesLoaded(ApiError,QList<MeetingFile>)),
            this, SLOT(onFilesLoaded(ApiError,QList<MeetingFile>)));
    connect(m_fileService, SIGNAL(fileUploaded(ApiError,MeetingFile)),
            this, SLOT(onFileUploaded(ApiError,MeetingFile)));
    connect(m_voteService, SIGNAL(rawJsonLoaded(ApiError,QJsonObject)),
            this, SLOT(onVoteRawJson(ApiError,QJsonObject)));
    connect(m_minutesService, SIGNAL(rawJsonLoaded(ApiError,QJsonObject)),
            this, SLOT(onMinutesRawJson(ApiError,QJsonObject)));

    m_mediaClient->setVideoViewfinder(m_videoViewfinder);
    m_signalingClient->connectToServer(m_joinResult.signalingServer, m_session->accessToken());
    connect(m_signalingClient, &SignalingClient::connected, this, [this]() {
        m_signalingClient->joinMeeting(m_joinResult.meeting.summary.id);
        appendChatLine(zh("5be7b3bbe7bb9f5d20e4bfa1e4bba4e9809ae98193e5b7b2e8bf9ee68ea5"));
    });

    m_mediaClient->connectToMediaServer(normalizedMediaEndpoint(),
                                        m_joinResult.meeting.summary.id,
                                        m_session->user().id);

    m_chatService->listMessages(m_joinResult.meeting.summary.id);
    refreshMembers();
    refreshWaitingRoom();
    refreshFiles();
    refreshVotes();
    refreshTodos();

    m_monitorTimer = new QTimer(this);
    m_monitorTimer->setInterval(20000);
    connect(m_monitorTimer, SIGNAL(timeout()), this, SLOT(sendHeartbeatAndQuality()));
    m_monitorTimer->start();
}

void MeetingWindow::closeEvent(QCloseEvent *event)
{
    if (m_monitorTimer) {
        m_monitorTimer->stop();
    }
    m_signalingClient->leaveMeeting(m_joinResult.meeting.summary.id);
    m_signalingClient->disconnectFromServer();
    m_mediaClient->disconnectFromMediaServer();
    m_meetingService->leaveMeeting(m_joinResult.meeting.summary.id);
    QMainWindow::closeEvent(event);
}
void MeetingWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    QMap<qint64, QImage>::const_iterator it;
    for (it = m_remoteVideoFrames.constBegin(); it != m_remoteVideoFrames.constEnd(); ++it) {
        renderRemoteVideoTile(it.key());
    }
    if (m_screenShareLabel && !m_screenShareFrames.isEmpty()) {
        const QImage image = m_screenShareFrames.constBegin().value();
        m_screenShareLabel->setPixmap(QPixmap::fromImage(image).scaled(m_screenShareLabel->size(),
                                                                       Qt::KeepAspectRatio,
                                                                       Qt::SmoothTransformation));
    }
}
void MeetingWindow::updateMediaButtons()
{
    if (m_audioButton) {
        m_audioButton->setText(m_mediaClient && m_mediaClient->audioEnabled()
                                   ? zh("e585b3e997ade9baa6e5858be9a38e")
                                   : zh("e68993e5bc80e9baa6e5858be9a38e"));
    }
    if (m_videoButton) {
        m_videoButton->setText(m_mediaClient && m_mediaClient->videoEnabled()
                                   ? zh("e585b3e997ade69184e5838fe5a4b4")
                                   : zh("e68993e5bc80e69184e5838fe5a4b4"));
    }
    if (m_screenShareButton) {
        m_screenShareButton->setText(m_mediaClient && m_mediaClient->screenShareEnabled()
                                         ? zh("e5819ce6ada2e585b1e4baabe5b18fe5b995")
                                         : zh("e5b18fe5b995e585b1e4baab"));
    }
}

MediaServerEndpoint MeetingWindow::normalizedMediaEndpoint() const
{
    MediaServerEndpoint endpoint = m_joinResult.mediaServer;
    const QString host = endpoint.host.trimmed().toLower();
    if (host.isEmpty() ||
        host == QStringLiteral("127.0.0.1") ||
        host == QStringLiteral("localhost") ||
        host == QStringLiteral("0.0.0.0")) {
        if (!m_joinResult.signalingServer.host.trimmed().isEmpty()) {
            endpoint.host = m_joinResult.signalingServer.host.trimmed();
        }
    }
    return endpoint;
}

void MeetingWindow::refreshMembers()
{
    m_memberService->listMembers(m_joinResult.meeting.summary.id);
}

void MeetingWindow::onMembersLoaded(const ApiError &error, const QList<MeetingMember> &members)
{
    m_memberList->clear();
    if (!error.ok()) {
        m_memberList->addItem(zh("e68890e59198e58aa0e8bdbde5a4b1e8b4a5efbc9a2531").arg(error.message));
        return;
    }
    for (int i = 0; i < members.size(); ++i) {
        const MeetingMember member = members.at(i);
        m_memberList->addItem(zh("2531205b25325d20e9baa6e5858be9a38eefbc9a253320e69184e5838fe5a4b4efbc9a2534")
                                  .arg(member.nickname,
                                       member.role,
                                       member.audioMuted ? zh("e585b3") : zh("e5bc80"),
                                       member.videoMuted ? zh("e585b3") : zh("e5bc80")));
    }
}

void MeetingWindow::refreshWaitingRoom()
{
    if (isHostLike()) {
        m_memberService->listWaitingRoom(m_joinResult.meeting.summary.id);
    }
}

void MeetingWindow::approveSelectedWaitingMember()
{
    reviewSelectedWaitingMember(true);
}

void MeetingWindow::rejectSelectedWaitingMember()
{
    reviewSelectedWaitingMember(false);
}

void MeetingWindow::reviewSelectedWaitingMember(bool approved)
{
    QListWidgetItem *item = m_waitingList->currentItem();
    if (!item) {
        appendChatLine(zh("5be7b3bbe7bb9f5d20e8afb7e98089e68ba9e7ad89e58099e5aea4e68890e59198"));
        return;
    }
    const qint64 userId = item->data(Qt::UserRole).toLongLong();
    if (userId > 0) {
        m_memberService->approveWaitingMember(m_joinResult.meeting.summary.id, userId, approved, QString());
    }
}

void MeetingWindow::onWaitingRoomLoaded(const ApiError &error, const QList<MeetingMember> &members)
{
    m_waitingList->clear();
    if (!error.ok()) {
        m_waitingList->addItem(error.message);
        return;
    }
    if (members.isEmpty()) {
        m_waitingList->addItem(zh("e69a82e697a0e5be85e5aea1e689b9e68890e59198"));
        return;
    }
    for (int i = 0; i < members.size(); ++i) {
        const MeetingMember member = members.at(i);
        QListWidgetItem *item = new QListWidgetItem(QStringLiteral("%1  #%2").arg(member.nickname).arg(member.userId));
        item->setData(Qt::UserRole, member.userId);
        m_waitingList->addItem(item);
    }
}

void MeetingWindow::onMemberOperationFinished(const ApiError &error)
{
    if (!error.ok()) {
        appendChatLine(error.message);
        return;
    }
    appendChatLine(zh("5be7b3bbe7bb9f5d20e5aea1e689b9e5b7b2e5a484e79086"));
    refreshMembers();
    refreshWaitingRoom();
}

void MeetingWindow::onMessagesLoaded(const ApiError &error, const QList<ChatMessage> &messages)
{
    if (!error.ok()) {
        appendChatLine(zh("5be7b3bbe7bb9f5d20e8818ae5a4a9e8aeb0e5bd95e58aa0e8bdbde5a4b1e8b4a5efbc9a2531").arg(error.message));
        return;
    }
    for (int i = 0; i < messages.size(); ++i) {
        const ChatMessage message = messages.at(i);
        appendChatLine(QStringLiteral("%1: %2").arg(message.senderName, message.content));
    }
}

void MeetingWindow::onMessageSent(const ApiError &error, const ChatMessage &message)
{
    if (!error.ok()) {
        appendChatLine(zh("5be7b3bbe7bb9f5d20e6b688e681afe58f91e98081e5a4b1e8b4a5efbc9a2531").arg(error.message));
        return;
    }
    appendChatLine(QStringLiteral("%1: %2").arg(message.senderName, message.content));
}

void MeetingWindow::sendChat()
{
    const QString content = m_chatEdit->text().trimmed();
    if (content.isEmpty()) {
        return;
    }
    m_chatEdit->clear();
    m_chatService->sendTextMessage(m_joinResult.meeting.summary.id, content);
}

void MeetingWindow::toggleAudio()
{
    m_mediaClient->setAudioEnabled(!m_mediaClient->audioEnabled());
    updateMediaButtons();
    m_signalingClient->sendMediaState(m_joinResult.meeting.summary.id,
                                      !m_mediaClient->audioEnabled(),
                                      !m_mediaClient->videoEnabled());
}

void MeetingWindow::toggleVideo()
{
    m_mediaClient->setVideoEnabled(!m_mediaClient->videoEnabled());
    updateMediaButtons();
    appendChatLine(m_mediaClient->videoEnabled() ? zh("5be7b3bbe7bb9f5d20e8a786e9a291e585b1e4baabe5b7b2e5bc80e590af") : zh("5be7b3bbe7bb9f5d20e8a786e9a291e585b1e4baabe5b7b2e585b3e997ad"));
    m_signalingClient->sendMediaState(m_joinResult.meeting.summary.id,
                                      !m_mediaClient->audioEnabled(),
                                      !m_mediaClient->videoEnabled());
}

void MeetingWindow::toggleScreenShare()
{
    const bool enabled = !m_mediaClient->screenShareEnabled();
    m_mediaClient->setScreenShareEnabled(enabled);
    updateMediaButtons();
    m_signalingClient->sendScreenShareState(m_joinResult.meeting.summary.id, enabled);
    appendChatLine(enabled ? zh("5be7b3bbe7bb9f5d20e5b18fe5b995e585b1e4baabe5b7b2e5bc80e590af")
                           : zh("5be7b3bbe7bb9f5d20e5b18fe5b995e585b1e4baabe5b7b2e585b3e997ad"));
}
void MeetingWindow::muteAll()
{
    m_memberService->muteAll(m_joinResult.meeting.summary.id, true, true);
}

void MeetingWindow::lockMeeting()
{
    m_meetingService->setMeetingLock(m_joinResult.meeting.summary.id, true);
}

void MeetingWindow::endMeeting()
{
    if (QMessageBox::question(this, zh("e7bb93e69d9fe4bc9ae8aeae"), zh("e7a1aee8aea4e7bb93e69d9fe5bd93e5898de4bc9ae8aeaeefbc9f"))
        != QMessageBox::Yes) {
        return;
    }
    m_meetingService->endMeeting(m_joinResult.meeting.summary.id);
    close();
}

void MeetingWindow::saveMinutes()
{
    m_minutesService->saveMinutes(m_joinResult.meeting.summary.id,
                                  m_minutesEdit->toPlainText(),
                                  m_conclusionEdit->toPlainText());
    appendChatLine(zh("5be7b3bbe7bb9f5d20e5b7b2e68f90e4baa4e4bc9ae8aeaee7baaae8a681e4bf9de5ad98e8afb7e6b182"));
}

void MeetingWindow::exportMinutes()
{
    const QString path = QFileDialog::getSaveFileName(this,
                                                      zh("e5afbce587bae7baaae8a681"),
                                                      QStringLiteral("meeting-minutes-%1.md").arg(m_joinResult.meeting.summary.meetingNo),
                                                      QStringLiteral("Markdown (*.md);;Text (*.txt)"));
    if (path.isEmpty()) {
        return;
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        appendChatLine(zh("5be7b3bbe7bb9f5d20e7baaae8a681e5afbce587bae5a4b1e8b4a5"));
        return;
    }
    QString content;
    content += QStringLiteral("# %1\n\n").arg(m_joinResult.meeting.summary.title);
    content += zh("232320e4bc9ae8aeaee69198e8a6810a");
    content += m_minutesEdit->toPlainText();
    content += QStringLiteral("\n\n");
    content += zh("232320e4bc9ae8aeaee7bb93e8aeba0a");
    content += m_conclusionEdit->toPlainText();
    content += QStringLiteral("\n");
    file.write(content.toUtf8());
    file.close();
    appendChatLine(zh("5be7b3bbe7bb9f5d20e7baaae8a681e5b7b2e5afbce587ba"));
}
void MeetingWindow::onSignalEvent(const QString &type, const QJsonObject &body)
{
    if (type == "CHAT_MSG_PUSH") {
        appendChatLine(QStringLiteral("%1: %2")
                           .arg(body.value("nickname").toString(),
                                body.value("content").toString()));
    } else if (type == "MEMBER_JOINED_PUSH" || type == "MEMBER_LEFT_PUSH"
               || type == "MEMBER_STATE_CHANGED_PUSH") {
        refreshMembers();
    } else if (type == "MEETING_ENDED_PUSH") {
        QMessageBox::information(this, zh("e4bc9ae8aeaee7bb93e69d9f"), zh("e4b8bbe68c81e4babae5b7b2e7bb93e69d9fe4bc9ae8aeae"));
        close();
    } else if (type == "KICKED_OUT_PUSH") {
        QMessageBox::warning(this, zh("e5b7b2e7a6bbe5bc80e4bc9ae8aeae"), zh("e4bda0e5b7b2e8a2abe4b8bbe68c81e4babae7a7bbe587bae4bc9ae8aeae"));
        close();
    } else if (type == "NETWORK_POLICY_PUSH") {
        appendChatLine(zh("5be7bd91e7bb9ce7ad96e795a55d202531").arg(QString::fromUtf8(QJsonDocument(body).toJson(QJsonDocument::Compact))));
    }
}

void MeetingWindow::onMediaStatus(const QString &message)
{
    m_mediaStatusLabel->setText(zh("e5aa92e4bd93e78ab6e68081efbc9a2531").arg(message));
}

void MeetingWindow::onRemoteVideoFrame(qint64 userId, const QImage &image, bool screenShare)
{
    if (image.isNull()) {
        return;
    }
    if (screenShare) {
        if (!m_screenShareLabel) {
            return;
        }
        m_screenShareFrames[userId] = image;
        const QPixmap pixmap = QPixmap::fromImage(image).scaled(m_screenShareLabel->size(),
                                                               Qt::KeepAspectRatio,
                                                               Qt::SmoothTransformation);
        m_screenShareLabel->setPixmap(pixmap);
        m_screenShareLabel->setToolTip(zh("e5b18fe5b995e585b1e4baabe794a8e688b7efbc9a2531").arg(userId));
        return;
    }

    if (m_remoteVideoLabels.contains(0)) {
        QLabel *emptyTile = m_remoteVideoLabels.take(0);
        m_remoteVideoGrid->removeWidget(emptyTile);
        emptyTile->deleteLater();
    }
    m_remoteVideoFrames[userId] = image;
    ensureRemoteVideoTile(userId);
    refreshRemoteVideoGrid();
    renderRemoteVideoTile(userId);
}

QLabel *MeetingWindow::ensureRemoteVideoTile(qint64 userId)
{
    if (m_remoteVideoLabels.contains(userId)) {
        return m_remoteVideoLabels.value(userId);
    }
    QLabel *label = new QLabel(m_remoteVideoGridWidget);
    label->setMinimumSize(160, 90);
    label->setAlignment(Qt::AlignCenter);
    label->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    label->setStyleSheet(QStringLiteral("background:#111827;color:#d1d5db;border-radius:4px;"));
    label->setText(userId == 0 ? zh("e8bf9ce7a88be8a786e9a291e7ad89e5be85e4b8ad") : zh("e8bf9ce7a88be794a8e688b7efbc9a2531").arg(userId));
    label->setToolTip(label->text());
    m_remoteVideoLabels.insert(userId, label);
    refreshRemoteVideoGrid();
    return label;
}

void MeetingWindow::refreshRemoteVideoGrid()
{
    if (!m_remoteVideoGrid) {
        return;
    }
    while (QLayoutItem *item = m_remoteVideoGrid->takeAt(0)) {
        Q_UNUSED(item);
    }

    QList<qint64> ids = m_remoteVideoLabels.keys();
    if (ids.removeAll(0) > 0 && ids.isEmpty()) {
        ids.append(0);
    }
    const int count = ids.size();
    int columns = 1;
    if (count > 1 && count <= 4) {
        columns = 2;
    } else if (count > 4) {
        columns = 3;
    }

    for (int i = 0; i < ids.size(); ++i) {
        QLabel *label = m_remoteVideoLabels.value(ids.at(i));
        if (!label) {
            continue;
        }
        m_remoteVideoGrid->addWidget(label, i / columns, i % columns);
    }
    for (int i = 0; i < ids.size(); ++i) {
        renderRemoteVideoTile(ids.at(i));
    }
}

void MeetingWindow::renderRemoteVideoTile(qint64 userId)
{
    QLabel *label = m_remoteVideoLabels.value(userId, 0);
    if (!label || !m_remoteVideoFrames.contains(userId)) {
        return;
    }
    const QImage image = m_remoteVideoFrames.value(userId);
    label->setPixmap(QPixmap::fromImage(image).scaled(label->size(),
                                                      Qt::KeepAspectRatio,
                                                      Qt::SmoothTransformation));
    label->setToolTip(zh("e8bf9ce7a88be794a8e688b7efbc9a2531").arg(userId));
}

void MeetingWindow::sendHeartbeatAndQuality()
{
    const qint64 meetingId = m_joinResult.meeting.summary.id;
    m_monitorService->sendHeartbeat(meetingId);
    m_monitorService->reportNetworkQuality(meetingId, 60, 0.01, 8, 800, 1200, "high");
}

void MeetingWindow::appendChatLine(const QString &line)
{
    m_chatView->append(line);
}

void MeetingWindow::setActiveNavButton(QPushButton *button)
{
    QList<QPushButton *> buttons;
    buttons << m_navMeetingCenterButton
            << m_navCollaborationButton
            << m_navMemberButton
            << m_navFileButton
            << m_navMinutesButton
            << m_navSettingsButton;
    for (int i = 0; i < buttons.size(); ++i) {
        QPushButton *nav = buttons.at(i);
        if (!nav) {
            continue;
        }
        nav->setObjectName(nav == button ? QStringLiteral("navButtonChecked") : QStringLiteral("navButton"));
        nav->style()->unpolish(nav);
        nav->style()->polish(nav);
    }
}

void MeetingWindow::showMeetingCenter()
{
    setActiveNavButton(m_navMeetingCenterButton);
    if (m_workbenchTabs) {
        m_workbenchTabs->setCurrentIndex(0);
    }
    refreshMembers();
    refreshWaitingRoom();
    appendChatLine(zh("5be7b3bbe7bb9f5d20e5b7b2e58887e68da2e588b0e4bc9ae8aeaee4b8ade5bf83"));
}

void MeetingWindow::showCollaborationPanel()
{
    setActiveNavButton(m_navCollaborationButton);
    if (m_workbenchTabs) {
        m_workbenchTabs->setCurrentIndex(1);
    }
    if (m_chatEdit) {
        m_chatEdit->setFocus();
    }
}

void MeetingWindow::showMemberPanel()
{
    setActiveNavButton(m_navMemberButton);
    if (m_workbenchTabs) {
        m_workbenchTabs->setCurrentIndex(0);
    }
    refreshMembers();
    refreshWaitingRoom();
    if (m_memberList) {
        m_memberList->setFocus();
    }
}

void MeetingWindow::showFilePanel()
{
    setActiveNavButton(m_navFileButton);
    if (m_workbenchTabs) {
        m_workbenchTabs->setCurrentIndex(3);
    }
    refreshFiles();
    refreshVotes();
    refreshTodos();
    if (m_fileList) {
        m_fileList->setFocus();
    }
}

void MeetingWindow::showVoteTodoPanel()
{
    setActiveNavButton(m_navFileButton);
    if (m_workbenchTabs) {
        m_workbenchTabs->setCurrentIndex(3);
    }
    refreshVotes();
    refreshTodos();
    if (m_voteTitleEdit) {
        m_voteTitleEdit->setFocus();
    }
}

void MeetingWindow::showMinutesPanel()
{
    setActiveNavButton(m_navMinutesButton);
    if (m_workbenchTabs) {
        m_workbenchTabs->setCurrentIndex(2);
    }
    if (m_minutesEdit) {
        m_minutesEdit->setFocus();
    }
}

void MeetingWindow::showSystemSettings()
{
    setActiveNavButton(m_navSettingsButton);
    const MediaServerEndpoint mediaEndpoint = normalizedMediaEndpoint();
    const QString text = QStringLiteral("%1\n%2%3\n%4%5\n%6%7:%8\n%9%10:%11\n%12%13")
                             .arg(m_joinResult.meeting.summary.title,
                                  zh("e4bc9ae8aeaee58fb7efbc9a"),
                                  m_joinResult.meeting.summary.meetingNo,
                                  zh("e794a8e688b7efbc9a"),
                                  m_session->user().nickname,
                                  zh("e4bfa1e4bba4e69c8de58aa1efbc9a"),
                                  m_joinResult.signalingServer.host)
                             .arg(m_joinResult.signalingServer.port)
                             .arg(zh("e5aa92e4bd93e69c8de58aa1efbc9a"),
                                  mediaEndpoint.host)
                             .arg(mediaEndpoint.port)
                             .arg(zh("e8a792e889b2efbc9a"),
                                  m_joinResult.selfMember.role);
    QMessageBox::information(this, zh("e7b3bbe7bb9fe8aebee7bdae"), text);
}

void MeetingWindow::refreshFiles()
{
    m_fileService->listFiles(m_joinResult.meeting.summary.id);
}

void MeetingWindow::uploadFile()
{
    const QString path = QFileDialog::getOpenFileName(this, zh("e98089e68ba9e69687e4bbb6"));
    if (!path.isEmpty()) {
        m_fileService->uploadFile(m_joinResult.meeting.summary.id, path);
    }
}

void MeetingWindow::downloadSelectedFile()
{
    QListWidgetItem *item = m_fileList->currentItem();
    if (!item) {
        appendChatLine(zh("5be7b3bbe7bb9f5d20e8afb7e98089e68ba9e69687e4bbb6"));
        return;
    }
    const int row = m_fileList->row(item);
    if (row < 0 || row >= m_files.size()) {
        return;
    }
    const MeetingFile fileInfo = m_files.at(row);
    const QString path = QFileDialog::getSaveFileName(this,
                                                      zh("e4bf9de5ad98e69687e4bbb6"),
                                                      fileInfo.fileName);
    if (path.isEmpty()) {
        return;
    }
    QNetworkReply *reply = m_fileService->downloadFile(fileInfo.id);
    connect(reply, &QNetworkReply::finished, this, [this, reply, path]() {
        if (reply->error() != QNetworkReply::NoError) {
            appendChatLine(reply->errorString());
            reply->deleteLater();
            return;
        }
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly)) {
            appendChatLine(zh("5be7b3bbe7bb9f5d20e69687e4bbb6e4bf9de5ad98e5a4b1e8b4a5"));
            reply->deleteLater();
            return;
        }
        file.write(reply->readAll());
        file.close();
        reply->deleteLater();
        appendChatLine(zh("5be7b3bbe7bb9f5d20e69687e4bbb6e4b88be8bdbde5ae8ce68890"));
    });
}
void MeetingWindow::onFilesLoaded(const ApiError &error, const QList<MeetingFile> &files)
{
    m_fileList->clear();
    m_files = files;
    if (!error.ok()) {
        m_fileList->addItem(error.message);
        return;
    }
    for (int i = 0; i < files.size(); ++i) {
        const MeetingFile file = files.at(i);
        m_fileList->addItem(QStringLiteral("%1  %2 bytes").arg(file.fileName).arg(file.fileSize));
    }
}

void MeetingWindow::onFileUploaded(const ApiError &error, const MeetingFile &)
{
    appendChatLine(error.ok() ? zh("5be7b3bbe7bb9f5d20e69687e4bbb6e4b88ae4bca0e68890e58a9f") : error.message);
    refreshFiles();
}

void MeetingWindow::refreshVotes()
{
    m_voteService->listVotes(m_joinResult.meeting.summary.id);
}

void MeetingWindow::createVote()
{
    QString title = m_voteTitleEdit->text().trimmed();
    if (title.isEmpty()) {
        title = zh("e68a95e7a5a8");
    }
    QStringList options = m_voteOptionsEdit->text().split(';', Qt::SkipEmptyParts);
    if (options.size() < 2) {
        options.clear();
        options << QStringLiteral("Agree") << QStringLiteral("Disagree");
    }
    m_voteService->createVote(m_joinResult.meeting.summary.id, title, options, false, false);
}

void MeetingWindow::submitFirstVoteOption()
{
    QListWidgetItem *item = m_voteList->currentItem();
    if (!item) {
        return;
    }
    const qint64 voteId = item->data(Qt::UserRole).toLongLong();
    const qint64 optionId = item->data(Qt::UserRole + 1).toLongLong();
    if (voteId > 0 && optionId > 0) {
        QList<qint64> ids;
        ids.append(optionId);
        m_voteService->submitVote(voteId, ids);
    }
}

void MeetingWindow::onVoteRawJson(const ApiError &error, const QJsonObject &data)
{
    if (!error.ok()) {
        appendChatLine(error.message);
        return;
    }
    m_voteList->clear();
    QJsonArray items = data.value("items").toArray();
    if (items.isEmpty() && data.contains("id")) {
        refreshVotes();
        return;
    }
    for (int i = 0; i < items.size(); ++i) {
        QJsonObject vote = items.at(i).toObject();
        QJsonArray options = vote.value("options").toArray();
        qint64 firstOptionId = 0;
        if (!options.isEmpty()) {
            firstOptionId = static_cast<qint64>(options.at(0).toObject().value("id").toDouble());
        }
        QListWidgetItem *item = new QListWidgetItem(QStringLiteral("#%1 %2 [%3]")
                                                        .arg(static_cast<qint64>(vote.value("id").toDouble()))
                                                        .arg(vote.value("title").toString())
                                                        .arg(vote.value("status").toString()));
        item->setData(Qt::UserRole, static_cast<qint64>(vote.value("id").toDouble()));
        item->setData(Qt::UserRole + 1, firstOptionId);
        m_voteList->addItem(item);
    }
}

void MeetingWindow::refreshTodos()
{
    m_minutesService->listTodos(m_joinResult.meeting.summary.id);
}

void MeetingWindow::createTodo()
{
    const QString title = m_todoTitleEdit->text().trimmed();
    if (!title.isEmpty()) {
        m_minutesService->createTodo(m_joinResult.meeting.summary.id, title, 0, QDateTime());
    }
}

void MeetingWindow::onMinutesRawJson(const ApiError &error, const QJsonObject &data)
{
    if (!error.ok()) {
        appendChatLine(error.message);
        return;
    }
    QJsonArray items = data.value("items").toArray();
    if (items.isEmpty() && data.contains("id")) {
        refreshTodos();
        return;
    }
    m_todoList->clear();
    for (int i = 0; i < items.size(); ++i) {
        QJsonObject todo = items.at(i).toObject();
        m_todoList->addItem(QStringLiteral("#%1 %2 status:%3")
                                .arg(static_cast<qint64>(todo.value("id").toDouble()))
                                .arg(todo.value("title").toString())
                                .arg(todo.value("status").toInt()));
    }
}

bool MeetingWindow::isHostLike() const
{
    return m_joinResult.selfMember.role == "host"
        || m_joinResult.selfMember.role == "co_host"
        || m_joinResult.selfMember.role == "admin";
}





