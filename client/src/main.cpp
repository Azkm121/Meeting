#include <QApplication>
#include "adminservice.h"
#include "apihttpclient.h"
#include "appconfig.h"
#include "authservice.h"
#include "chatservice.h"
#include "clientmonitorservice.h"
#include "fileservice.h"
#include "loginwindow.h"
#include "mainwindow.h"
#include "mediaclient.h"
#include "memberservice.h"
#include "meetingservice.h"
#include "minutesservice.h"
#include "signalingclient.h"
#include "usersession.h"
#include "userservice.h"
#include "voteservice.h"
#include "meetingwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("VisionCloud Meeting System"));
    QApplication::setApplicationVersion(QStringLiteral("1.0.0"));

    qRegisterMetaType<ApiError>("ApiError");
    qRegisterMetaType<ServerEndpoint>("ServerEndpoint");
    qRegisterMetaType<MediaServerEndpoint>("MediaServerEndpoint");
    qRegisterMetaType<UserProfile>("UserProfile");
    qRegisterMetaType<MeetingMember>("MeetingMember");
    qRegisterMetaType<MeetingSummary>("MeetingSummary");
    qRegisterMetaType<MeetingDetail>("MeetingDetail");
    qRegisterMetaType<JoinMeetingResult>("JoinMeetingResult");
    qRegisterMetaType<ChatMessage>("ChatMessage");
    qRegisterMetaType<QList<MeetingMember> >("QList<MeetingMember>");
    qRegisterMetaType<QList<MeetingSummary> >("QList<MeetingSummary>");
    qRegisterMetaType<QList<ChatMessage> >("QList<ChatMessage>");

    AppConfig config;
    UserSession session;
    ApiHttpClient httpClient;
    httpClient.setBaseUrl(config.baseUrl());
    httpClient.setSession(&session);

    AuthService authService(&httpClient, &session);
    UserService userService(&httpClient);
    MeetingService meetingService(&httpClient);
    MemberService memberService(&httpClient);
    ChatService chatService(&httpClient);
    FileService fileService(&httpClient);
    VoteService voteService(&httpClient);
    MinutesService minutesService(&httpClient);
    ClientMonitorService monitorService(&httpClient);
    AdminService adminService(&httpClient);
    Q_UNUSED(userService);
    Q_UNUSED(adminService);

    SignalingClient signalingClient;
    MediaClient mediaClient;

    LoginWindow loginWindow(&authService);
    MainWindow *mainWindow = 0;
    MeetingWindow *meetingWindow = 0;

    QObject::connect(&loginWindow, &LoginWindow::apiBaseUrlChanged,
                     [&](const QUrl &url) {
        if (url.isValid() && !url.isEmpty()) {
            httpClient.setBaseUrl(url);
        }
    });

    QObject::connect(&loginWindow, &LoginWindow::loginSucceeded,
                     [&](const ServerEndpoint &) {
        loginWindow.hide();
        if (!mainWindow) {
            mainWindow = new MainWindow(&session, &authService, &meetingService, &adminService);
            QObject::connect(mainWindow, &MainWindow::openMeetingRequested,
                             [&](const JoinMeetingResult &result) {
                if (meetingWindow) {
                    meetingWindow->close();
                    meetingWindow->deleteLater();
                    meetingWindow = 0;
                }
                meetingWindow = new MeetingWindow(result,
                                                  &session,
                                                  &meetingService,
                                                  &memberService,
                                                  &chatService,
                                                  &fileService,
                                                  &voteService,
                                                  &minutesService,
                                                  &monitorService,
                                                  &signalingClient,
                                                  &mediaClient);
                meetingWindow->show();
            });
        }
        mainWindow->show();
    });

    QObject::connect(&authService, &AuthService::logoutFinished,
                     [&](const ApiError &) {
        if (meetingWindow) {
            meetingWindow->close();
            meetingWindow = 0;
        }
        if (mainWindow) {
            mainWindow->hide();
        }
        loginWindow.show();
    });

    loginWindow.show();
    return app.exec();
}
