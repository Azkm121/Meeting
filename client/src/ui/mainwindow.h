#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "apitypes.h"

class UserSession;
class MeetingService;
class AuthService;
class QLineEdit;
class QCheckBox;
class QListWidget;
class QLabel;
class QTimer;
class QDateTimeEdit;
class AdminService;
class AdminWindow;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(UserSession *session,
                        AuthService *authService,
                        MeetingService *meetingService,
                        AdminService *adminService,
                        QWidget *parent = 0);

signals:
    void openMeetingRequested(const JoinMeetingResult &result);

private slots:
    void onCreateMeeting();
    void onJoinMeeting();
    void onRefreshHistory();
    void onOpenAdminWindow();
    void onMeetingCreated(const ApiError &error, const MeetingDetail &meeting);
    void onMeetingJoined(const ApiError &error, const JoinMeetingResult &result);
    void onHistoryLoaded(const ApiError &error, const QList<MeetingSummary> &meetings);
    void pollWaitingRoomApproval();
    void onLogout();

private:
    UserSession *m_session;
    AuthService *m_authService;
    MeetingService *m_meetingService;
    AdminService *m_adminService;
    QLabel *m_userLabel;
    QLineEdit *m_titleEdit;
    QLineEdit *m_createPasswordEdit;
    QCheckBox *m_waitingRoomCheck;
    QCheckBox *m_scheduleCheck;
    QDateTimeEdit *m_scheduleEdit;
    QLineEdit *m_joinNoEdit;
    QLineEdit *m_joinPasswordEdit;
    QListWidget *m_historyList;
    QTimer *m_waitingApprovalTimer;
    QString m_waitingMeetingNo;
    QString m_waitingMeetingPassword;
    AdminWindow *m_adminWindow;
};

#endif
