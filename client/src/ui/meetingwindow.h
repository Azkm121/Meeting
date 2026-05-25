#ifndef MEETINGWINDOW_H
#define MEETINGWINDOW_H

#include <QMainWindow>
#include <QMap>
#include "apitypes.h"

class UserSession;
class MeetingService;
class MemberService;
class ChatService;
class FileService;
class VoteService;
class MinutesService;
class ClientMonitorService;
class SignalingClient;
class MediaClient;
class QListWidget;
class QTextEdit;
class QLineEdit;
class QLabel;
class QGridLayout;
class QTimer;
class QPushButton;
class QCameraViewfinder;
class QImage;
class QResizeEvent;
class QWidget;
class QTabWidget;

class MeetingWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MeetingWindow(const JoinMeetingResult &joinResult,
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
                           QWidget *parent = 0);

protected:
    void closeEvent(QCloseEvent *event);
    void resizeEvent(QResizeEvent *event);

private slots:
    void refreshMembers();
    void onMembersLoaded(const ApiError &error, const QList<MeetingMember> &members);
    void refreshWaitingRoom();
    void approveSelectedWaitingMember();
    void rejectSelectedWaitingMember();
    void onWaitingRoomLoaded(const ApiError &error, const QList<MeetingMember> &members);
    void onMemberOperationFinished(const ApiError &error);
    void onMessagesLoaded(const ApiError &error, const QList<ChatMessage> &messages);
    void onMessageSent(const ApiError &error, const ChatMessage &message);
    void sendChat();
    void toggleAudio();
    void toggleVideo();
    void toggleScreenShare();
    void muteAll();
    void lockMeeting();
    void endMeeting();
    void saveMinutes();
    void exportMinutes();
    void refreshFiles();
    void uploadFile();
    void downloadSelectedFile();
    void onFilesLoaded(const ApiError &error, const QList<MeetingFile> &files);
    void onFileUploaded(const ApiError &error, const MeetingFile &file);
    void refreshVotes();
    void createVote();
    void submitFirstVoteOption();
    void onVoteRawJson(const ApiError &error, const QJsonObject &data);
    void refreshTodos();
    void createTodo();
    void onMinutesRawJson(const ApiError &error, const QJsonObject &data);
    void onSignalEvent(const QString &type, const QJsonObject &body);
    void onMediaStatus(const QString &message);
    void onRemoteVideoFrame(qint64 userId, const QImage &image, bool screenShare);
    void sendHeartbeatAndQuality();
    void showMeetingCenter();
    void showCollaborationPanel();
    void showMemberPanel();
    void showFilePanel();
    void showVoteTodoPanel();
    void showMinutesPanel();
    void showSystemSettings();

private:
    void appendChatLine(const QString &line);
    void updateMediaButtons();
    void setActiveNavButton(QPushButton *button);
    MediaServerEndpoint normalizedMediaEndpoint() const;
    void reviewSelectedWaitingMember(bool approved);
    QLabel *ensureRemoteVideoTile(qint64 userId);
    void refreshRemoteVideoGrid();
    void renderRemoteVideoTile(qint64 userId);
    bool isHostLike() const;

private:
    JoinMeetingResult m_joinResult;
    UserSession *m_session;
    MeetingService *m_meetingService;
    MemberService *m_memberService;
    ChatService *m_chatService;
    FileService *m_fileService;
    VoteService *m_voteService;
    MinutesService *m_minutesService;
    ClientMonitorService *m_monitorService;
    SignalingClient *m_signalingClient;
    MediaClient *m_mediaClient;

    QLabel *m_titleLabel;
    QLabel *m_mediaStatusLabel;
    QPushButton *m_audioButton;
    QPushButton *m_videoButton;
    QPushButton *m_screenShareButton;
    QPushButton *m_navMeetingCenterButton;
    QPushButton *m_navCollaborationButton;
    QPushButton *m_navMemberButton;
    QPushButton *m_navFileButton;
    QPushButton *m_navMinutesButton;
    QPushButton *m_navSettingsButton;
    QTabWidget *m_workbenchTabs;
    QListWidget *m_memberList;
    QListWidget *m_waitingList;
    QTextEdit *m_chatView;
    QLineEdit *m_chatEdit;
    QTextEdit *m_minutesEdit;
    QTextEdit *m_conclusionEdit;
    QListWidget *m_fileList;
    QListWidget *m_voteList;
    QListWidget *m_todoList;
    QLineEdit *m_voteTitleEdit;
    QLineEdit *m_voteOptionsEdit;
    QLineEdit *m_todoTitleEdit;
    QList<MeetingFile> m_files;
    QCameraViewfinder *m_videoViewfinder;
    QWidget *m_remoteVideoGridWidget;
    QGridLayout *m_remoteVideoGrid;
    QLabel *m_screenShareLabel;
    QMap<qint64, QLabel *> m_remoteVideoLabels;
    QMap<qint64, QImage> m_remoteVideoFrames;
    QMap<qint64, QImage> m_screenShareFrames;
    QTimer *m_monitorTimer;
};

#endif




