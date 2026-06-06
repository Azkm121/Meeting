#include <csignal>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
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

static std::string trim(const std::string &value)
{
    const std::string whitespace = " \t\r\n";
    const size_t begin = value.find_first_not_of(whitespace);
    if (begin == std::string::npos) {
        return "";
    }
    const size_t end = value.find_last_not_of(whitespace);
    return value.substr(begin, end - begin + 1);
}

static std::map<std::string, std::string> loadConfig(const std::string &path)
{
    std::map<std::string, std::string> config;
    std::ifstream in(path.c_str());
    std::string line;
    while (std::getline(in, line)) {
        const size_t comment = line.find('#');
        if (comment != std::string::npos) {
            line = line.substr(0, comment);
        }
        const size_t eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        config[trim(line.substr(0, eq))] = trim(line.substr(eq + 1));
    }
    return config;
}

static int configInt(const std::map<std::string, std::string> &config, const std::string &key, int fallback)
{
    std::map<std::string, std::string>::const_iterator it = config.find(key);
    if (it == config.end() || it->second.empty()) {
        return fallback;
    }
    return std::atoi(it->second.c_str());
}

static std::string configString(const std::map<std::string, std::string> &config,
                                const std::string &key,
                                const std::string &fallback)
{
    std::map<std::string, std::string>::const_iterator it = config.find(key);
    return it == config.end() ? fallback : it->second;
}

int main()
{
    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);

    const std::map<std::string, std::string> config = loadConfig("config/server.conf");
    const int httpPort = configInt(config, "http_port", 8080);
    const int signalingPort = configInt(config, "tcp_signaling_port", 9001);
    const int mediaPort = configInt(config, "udp_media_port", 9000);

    InMemoryDatabase database;
    PasswordHasher passwordHasher;
    TokenManager tokenManager;
    tokenManager.setTokenTtlSeconds(configInt(config, "token_ttl_seconds", 7200));

#ifdef USE_REDIS
    if (configInt(config, "redis_enabled", 0) == 1) {
        const bool redisOk = tokenManager.connectRedis(configString(config, "redis_host", "127.0.0.1"),
                                                       configInt(config, "redis_port", 6379),
                                                       configString(config, "redis_password", ""),
                                                       configInt(config, "redis_db", 0));
        std::cout << (redisOk ? "Redis token backend connected\n" : "Redis token backend connect failed, using memory fallback\n");
    }
#endif

    Router router;

    AuthModule auth(&database, &passwordHasher, &tokenManager);
    auth.setAllowDuplicateLogin(configInt(config, "allow_duplicate_login", 0) == 1);
    UserModule user(&database, &passwordHasher);
    MeetingModule meeting(&database, &passwordHasher);
    MemberModule member(&database);
    ChatModule chat(&database);
    FileModule file(&database);
    VoteModule vote(&database);
    MinutesModule minutes(&database);
    ClientMonitorModule clientMonitor;
    AdminModule admin(&database, &tokenManager);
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

    HttpServer httpServer(httpPort, router, &tokenManager);
    SignalingServer signalingServer(signalingPort, &tokenManager);
    MediaServer mediaServer(mediaPort);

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
