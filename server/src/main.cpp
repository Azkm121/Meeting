#include <csignal>
#include <iostream>
#include <thread>
#include "auth_module.h"
#include "chat_module.h"
#include "collaboration_modules.h"
#include "http_server.h"
#include "in_memory_database.h"
#include "media_server.h"
#include "meeting_module.h"
#include "member_module.h"
#include "password_hasher.h"
#include "signaling_server.h"
#include "token_manager.h"
#include "user_module.h"

static bool g_running = true;

static void onSignal(int)
{
    g_running = false;
}

int main()
{
    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);

    InMemoryDatabase database;
    PasswordHasher passwordHasher;
    TokenManager tokenManager;
    Router router;

    AuthModule auth(&database, &passwordHasher, &tokenManager);
    UserModule user(&database, &passwordHasher);
    MeetingModule meeting(&database, &passwordHasher);
    MemberModule member(&database);
    ChatModule chat(&database);
    FileModule file(&database);
    VoteModule vote(&database);
    MinutesModule minutes(&database);
    ClientMonitorModule clientMonitor;
    AdminModule admin(&database);
    OpsModule ops;

    auth.registerRoutes(&router);
    user.registerRoutes(&router);
    meeting.registerRoutes(&router);
    member.registerRoutes(&router);
    chat.registerRoutes(&router);
    file.registerRoutes(&router);
    vote.registerRoutes(&router);
    minutes.registerRoutes(&router);
    clientMonitor.registerRoutes(&router);
    admin.registerRoutes(&router);
    ops.registerRoutes(&router);

    HttpServer httpServer(8080, router, &tokenManager);
    SignalingServer signalingServer(9001, &tokenManager);
    MediaServer mediaServer(9000);

    if (!httpServer.start()) {
        return 1;
    }
    signalingServer.start();
    mediaServer.start();

    std::cout << "meeting_server started. default admin/admin123\n";
    while (g_running) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    httpServer.stop();
    signalingServer.stop();
    mediaServer.stop();
    return 0;
}
