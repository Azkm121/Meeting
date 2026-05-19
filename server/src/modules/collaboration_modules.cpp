#include "collaboration_modules.h"

#include <algorithm>
#include <cerrno>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <sstream>
#include <set>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif
#include "api_response.h"
#include "json.h"
#include "serializers.h"

static std::vector<std::string> parseOptions(const std::string &raw)
{
    std::vector<std::string> options;
    std::string current;
    bool inString = false;
    for (size_t i = 0; i < raw.size(); ++i) {
        char c = raw[i];
        if (c == '"') {
            if (inString) {
                options.push_back(current);
                current.clear();
            }
            inString = !inString;
        } else if (inString) {
            current += c;
        }
    }
    if (options.empty() && !raw.empty()) {
        options.push_back(raw);
    }
    return options;
}


static std::string headerValue(const HttpRequest &req, const std::string &name)
{
    std::map<std::string, std::string>::const_iterator it = req.headers.find(name);
    return it == req.headers.end() ? "" : it->second;
}

static std::string lowerCopy(const std::string &value)
{
    std::string out = value;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

static std::string baseName(const std::string &path)
{
    size_t pos = path.find_last_of("/\\");
    return pos == std::string::npos ? path : path.substr(pos + 1);
}

static bool allowedUploadName(const std::string &name)
{
    const std::string lower = lowerCopy(name);
    const char *allowed[] = {".txt", ".md", ".pdf", ".doc", ".docx", ".xls", ".xlsx", ".ppt", ".pptx", ".png", ".jpg", ".jpeg", ".zip"};
    for (size_t i = 0; i < sizeof(allowed) / sizeof(allowed[0]); ++i) {
        if (lower.size() >= std::string(allowed[i]).size() && lower.rfind(allowed[i]) == lower.size() - std::string(allowed[i]).size()) {
            return true;
        }
    }
    return false;
}

static bool ensureDir(const std::string &path)
{
#ifdef _WIN32
    return _mkdir(path.c_str()) == 0 || errno == EEXIST;
#else
    return mkdir(path.c_str(), 0755) == 0 || errno == EEXIST;
#endif
}

static bool parseMultipartFile(const HttpRequest &req, std::string *fileName, std::string *contentType, std::string *content)
{
    const std::string type = headerValue(req, "content-type");
    const std::string marker = "boundary=";
    size_t boundaryPos = type.find(marker);
    if (boundaryPos == std::string::npos) {
        return false;
    }
    std::string boundary = "--" + type.substr(boundaryPos + marker.size());
    size_t partStart = req.body.find(boundary);
    if (partStart == std::string::npos) {
        return false;
    }
    partStart += boundary.size();
    if (req.body.compare(partStart, 2, "\r\n") == 0) {
        partStart += 2;
    }
    size_t headerEnd = req.body.find("\r\n\r\n", partStart);
    if (headerEnd == std::string::npos) {
        return false;
    }
    std::string partHeader = req.body.substr(partStart, headerEnd - partStart);
    size_t filenamePos = partHeader.find("filename=\"");
    if (filenamePos == std::string::npos) {
        return false;
    }
    filenamePos += 10;
    size_t filenameEnd = partHeader.find('"', filenamePos);
    if (filenameEnd == std::string::npos) {
        return false;
    }
    *fileName = baseName(partHeader.substr(filenamePos, filenameEnd - filenamePos));
    size_t typePos = lowerCopy(partHeader).find("content-type:");
    if (typePos != std::string::npos) {
        size_t lineEnd = partHeader.find("\r\n", typePos);
        *contentType = partHeader.substr(typePos + 13, lineEnd == std::string::npos ? std::string::npos : lineEnd - typePos - 13);
        while (!contentType->empty() && std::isspace(static_cast<unsigned char>((*contentType)[0]))) contentType->erase(contentType->begin());
    } else {
        *contentType = "application/octet-stream";
    }
    size_t dataStart = headerEnd + 4;
    size_t dataEnd = req.body.find("\r\n" + boundary, dataStart);
    if (dataEnd == std::string::npos) {
        return false;
    }
    *content = req.body.substr(dataStart, dataEnd - dataStart);
    return true;
}
static std::vector<long long> parseIds(const std::string &raw)
{
    std::vector<long long> ids;
    std::string number;
    for (size_t i = 0; i < raw.size(); ++i) {
        char c = raw[i];
        if ((c >= '0' && c <= '9') || c == '-') {
            number += c;
        } else if (!number.empty()) {
            ids.push_back(std::atoll(number.c_str()));
            number.clear();
        }
    }
    if (!number.empty()) {
        ids.push_back(std::atoll(number.c_str()));
    }
    return ids;
}

FileModule::FileModule(InMemoryDatabase *db) : m_db(db) {}

void FileModule::registerRoutes(Router *router)
{
    router->add("GET", "/meetings/{meeting_id}/files", [this](const HttpRequest &, const std::map<std::string, std::string> &p) {
        const long long meetingId = std::atoll(p.at("meeting_id").c_str());
        std::vector<MeetingFileRecord> files = m_db->listFiles(meetingId);
        std::vector<std::string> items;
        for (size_t i = 0; i < files.size(); ++i) {
            items.push_back(meetingFileToJson(files[i]));
        }
        HttpResponse response;
        response.body = ApiResponse::success(json::array(items));
        return response;
    });
    router->add("POST", "/meetings/{meeting_id}/files", [this](const HttpRequest &req, const std::map<std::string, std::string> &p) {
        const long long meetingId = std::atoll(p.at("meeting_id").c_str());
        std::string fileName;
        std::string fileType;
        std::string content;
        HttpResponse response;
        if (!parseMultipartFile(req, &fileName, &fileType, &content)) {
            response.body = ApiResponse::error(10001, "multipart file required");
            return response;
        }
        const long long maxBytes = 20LL * 1024LL * 1024LL;
        if (static_cast<long long>(content.size()) > maxBytes) {
            response.body = ApiResponse::error(40001, "file too large");
            return response;
        }
        if (!allowedUploadName(fileName)) {
            response.body = ApiResponse::error(40002, "file type not allowed");
            return response;
        }
        ensureDir("uploads");
        std::ostringstream storedName;
        storedName << "uploads/meeting_" << meetingId << "_" << std::time(0) << "_" << fileName;
        std::ofstream out(storedName.str().c_str(), std::ios::binary);
        if (!out) {
            response.body = ApiResponse::error(50001, "save file failed");
            return response;
        }
        out.write(content.data(), static_cast<std::streamsize>(content.size()));
        out.close();
        User user;
        m_db->findUserById(req.userId, &user);
        MeetingFileRecord file = m_db->addFile(meetingId,
                                               req.userId,
                                               user.nickname,
                                               fileName,
                                               static_cast<long long>(content.size()),
                                               fileType,
                                               storedName.str());
        m_db->addOperationLog(req.userId, "UPLOAD_FILE", "file", file.id, file.fileName);
        response.body = ApiResponse::success(meetingFileToJson(file));
        return response;
    });
    router->add("GET", "/files/{file_id}/download", [this](const HttpRequest &, const std::map<std::string, std::string> &p) {
        MeetingFileRecord file;
        HttpResponse response;
        response.contentType = "application/octet-stream";
        if (!m_db->findFile(std::atoll(p.at("file_id").c_str()), &file)) {
            response.status = 404;
            response.contentType = "application/json; charset=utf-8";
            response.body = ApiResponse::error(40001, "file not found");
            return response;
        }
        std::ifstream in(file.storagePath.c_str(), std::ios::binary);
        if (!in) {
            response.status = 404;
            response.contentType = "application/json; charset=utf-8";
            response.body = ApiResponse::error(40001, "file body not found");
            return response;
        }
        std::ostringstream content;
        content << in.rdbuf();
        response.headers["Content-Disposition"] = "attachment; filename=\"" + file.fileName + "\"";
        response.body = content.str();
        return response;
    });
}

VoteModule::VoteModule(InMemoryDatabase *db) : m_db(db) {}

void VoteModule::registerRoutes(Router *router)
{
    router->add("GET", "/meetings/{meeting_id}/votes", [this](const HttpRequest &, const std::map<std::string, std::string> &p) {
        const long long meetingId = std::atoll(p.at("meeting_id").c_str());
        std::vector<Vote> votes = m_db->listVotes(meetingId);
        std::vector<std::string> items;
        for (size_t i = 0; i < votes.size(); ++i) {
            items.push_back(voteToJson(votes[i]));
        }
        HttpResponse response;
        response.body = ApiResponse::success(json::array(items));
        return response;
    });
    router->add("POST", "/meetings/{meeting_id}/votes", [this](const HttpRequest &req, const std::map<std::string, std::string> &p) {
        std::map<std::string, std::string> body = json::parseFlatObject(req.body);
        std::vector<std::string> options = parseOptions(body["options"]);
        if (options.size() < 2) {
            options.clear();
            options.push_back("Agree");
            options.push_back("Disagree");
        }
        Vote vote = m_db->createVote(std::atoll(p.at("meeting_id").c_str()),
                                     req.userId,
                                     body["title"].empty() ? "Vote" : body["title"],
                                     options,
                                     body["multiple"] == "true",
                                     body["anonymous"] == "true");
        HttpResponse response;
        m_db->addOperationLog(req.userId, "CREATE_VOTE", "vote", vote.id, vote.title);
        response.body = ApiResponse::success(voteToJson(vote));
        return response;
    });
    router->add("POST", "/votes/{vote_id}/submit", [this](const HttpRequest &req, const std::map<std::string, std::string> &p) {
        std::map<std::string, std::string> body = json::parseFlatObject(req.body);
        std::vector<long long> optionIds = parseIds(body["option_ids"]);
        HttpResponse response;
        if (!m_db->submitVote(std::atoll(p.at("vote_id").c_str()), req.userId, optionIds)) {
            response.body = ApiResponse::error(10001, "submit vote failed");
            return response;
        }
        response.body = ApiResponse::success();
        return response;
    });
    router->add("POST", "/votes/{vote_id}/close", [this](const HttpRequest &, const std::map<std::string, std::string> &p) {
        HttpResponse response;
        if (!m_db->closeVote(std::atoll(p.at("vote_id").c_str()))) {
            response.body = ApiResponse::error(10001, "close vote failed");
            return response;
        }
        response.body = ApiResponse::success();
        return response;
    });
    router->add("GET", "/votes/{vote_id}/result", [this](const HttpRequest &, const std::map<std::string, std::string> &p) {
        Vote vote;
        HttpResponse response;
        if (!m_db->findVote(std::atoll(p.at("vote_id").c_str()), &vote)) {
            response.body = ApiResponse::error(10001, "vote not found");
            return response;
        }
        response.body = ApiResponse::success(voteResultToJson(vote));
        return response;
    });
}

MinutesModule::MinutesModule(InMemoryDatabase *db) : m_db(db) {}

void MinutesModule::registerRoutes(Router *router)
{
    router->add("GET", "/meetings/{meeting_id}/minutes", [this](const HttpRequest &, const std::map<std::string, std::string> &p) {
        MeetingMinutes minutes = m_db->getMinutes(std::atoll(p.at("meeting_id").c_str()));
        HttpResponse response;
        response.body = ApiResponse::success(minutesToJson(minutes));
        return response;
    });
    router->add("PUT", "/meetings/{meeting_id}/minutes", [this](const HttpRequest &req, const std::map<std::string, std::string> &p) {
        std::map<std::string, std::string> body = json::parseFlatObject(req.body);
        const long long meetingId = std::atoll(p.at("meeting_id").c_str());
        m_db->saveMinutes(meetingId, req.userId, body["summary"], body["conclusion"]);
        m_db->addOperationLog(req.userId, "SAVE_MINUTES", "meeting", meetingId, "");
        HttpResponse response;
        response.body = ApiResponse::success();
        return response;
    });
    router->add("GET", "/meetings/{meeting_id}/todos", [this](const HttpRequest &, const std::map<std::string, std::string> &p) {
        std::vector<MeetingTodo> todos = m_db->listTodos(std::atoll(p.at("meeting_id").c_str()));
        std::vector<std::string> items;
        for (size_t i = 0; i < todos.size(); ++i) {
            items.push_back(todoToJson(todos[i]));
        }
        HttpResponse response;
        response.body = ApiResponse::success(json::array(items));
        return response;
    });
    router->add("POST", "/meetings/{meeting_id}/todos", [this](const HttpRequest &req, const std::map<std::string, std::string> &p) {
        std::map<std::string, std::string> body = json::parseFlatObject(req.body);
        long long assigneeId = std::atoll(body["assignee_id"].c_str());
        User assignee;
        std::string assigneeName;
        if (assigneeId > 0 && m_db->findUserById(assigneeId, &assignee)) {
            assigneeName = assignee.nickname;
        }
        MeetingTodo todo = m_db->createTodo(std::atoll(p.at("meeting_id").c_str()),
                                            body["title"],
                                            assigneeId,
                                            assigneeName,
                                            body["deadline"]);
        HttpResponse response;
        m_db->addOperationLog(req.userId, "CREATE_TODO", "todo", todo.id, todo.title);
        response.body = ApiResponse::success(todoToJson(todo));
        return response;
    });
    router->add("PUT", "/todos/{todo_id}", [this](const HttpRequest &req, const std::map<std::string, std::string> &p) {
        std::map<std::string, std::string> body = json::parseFlatObject(req.body);
        long long assigneeId = std::atoll(body["assignee_id"].c_str());
        User assignee;
        std::string assigneeName;
        if (assigneeId > 0 && m_db->findUserById(assigneeId, &assignee)) {
            assigneeName = assignee.nickname;
        }
        int status = body["status"].empty() ? -1 : std::atoi(body["status"].c_str());
        HttpResponse response;
        if (!m_db->updateTodo(std::atoll(p.at("todo_id").c_str()),
                              body["title"],
                              assigneeId,
                              assigneeName,
                              body["deadline"],
                              status)) {
            response.body = ApiResponse::error(10001, "todo not found");
            return response;
        }
        response.body = ApiResponse::success();
        return response;
    });
}

void ClientMonitorModule::registerRoutes(Router *router)
{
    router->add("POST", "/client/heartbeat", [](const HttpRequest &, const std::map<std::string, std::string> &) {
        std::string data = json::object({{"server_time", json::quote("")}});
        HttpResponse response;
        response.body = ApiResponse::success(data);
        return response;
    });
    router->add("POST", "/client/network-quality", [](const HttpRequest &, const std::map<std::string, std::string> &) {
        HttpResponse response;
        response.body = ApiResponse::success();
        return response;
    });
}

AdminModule::AdminModule(InMemoryDatabase *db, TokenManager *tokens) : m_db(db), m_tokens(tokens) {}

void AdminModule::registerRoutes(Router *router)
{
    router->add("GET", "/admin/users", [this](const HttpRequest &, const std::map<std::string, std::string> &) {
        std::vector<User> users = m_db->listUsers();
        std::vector<std::string> items;
        for (size_t i = 0; i < users.size(); ++i) {
            items.push_back(userToJson(users[i]));
        }
        HttpResponse response;
        response.body = ApiResponse::success(json::array(items));
        return response;
    });
    router->add("POST", "/admin/users/{user_id}/blacklist", [this](const HttpRequest &req, const std::map<std::string, std::string> &p) {
        return this->updateUserStatus(req, std::atoll(p.at("user_id").c_str()), 2, "BLACKLIST_USER");
    });
    router->add("POST", "/admin/users/{user_id}/unblacklist", [this](const HttpRequest &req, const std::map<std::string, std::string> &p) {
        return this->updateUserStatus(req, std::atoll(p.at("user_id").c_str()), 1, "UNBLACKLIST_USER");
    });
    router->add("POST", "/admin/users/{user_id}/disable", [this](const HttpRequest &req, const std::map<std::string, std::string> &p) {
        return this->updateUserStatus(req, std::atoll(p.at("user_id").c_str()), 0, "DISABLE_USER");
    });
    router->add("POST", "/admin/users/{user_id}/enable", [this](const HttpRequest &req, const std::map<std::string, std::string> &p) {
        return this->updateUserStatus(req, std::atoll(p.at("user_id").c_str()), 1, "ENABLE_USER");
    });
    router->add("POST", "/admin/users/{user_id}/kick", [this](const HttpRequest &req, const std::map<std::string, std::string> &p) {
        const long long userId = std::atoll(p.at("user_id").c_str());
        if (m_tokens) {
            m_tokens->revokeUserTokens(userId);
        }
        m_db->addOperationLog(req.userId, "KICK_USER", "user", userId, "admin kick offline");
        HttpResponse response;
        response.body = ApiResponse::success();
        return response;
    });
    router->add("GET", "/admin/online-users", [this](const HttpRequest &, const std::map<std::string, std::string> &) {
        std::vector<User> users = m_db->listUsers();
        std::set<long long> online = m_tokens ? m_tokens->onlineUserIds() : std::set<long long>();
        std::vector<std::string> items;
        for (size_t i = 0; i < users.size(); ++i) {
            if (online.find(users[i].id) != online.end()) {
                items.push_back(userToJson(users[i]));
            }
        }
        HttpResponse response;
        response.body = ApiResponse::success(json::array(items));
        return response;
    });
    router->add("GET", "/admin/active-meetings", [this](const HttpRequest &, const std::map<std::string, std::string> &) {
        std::vector<Meeting> meetings = m_db->listMeetings();
        std::vector<std::string> items;
        for (size_t i = 0; i < meetings.size(); ++i) {
            if (meetings[i].status == 1) {
                items.push_back(meetingSummaryToJson(meetings[i], m_db->memberCount(meetings[i].id)));
            }
        }
        HttpResponse response;
        response.body = ApiResponse::success(json::array(items));
        return response;
    });
    router->add("GET", "/admin/operation-logs", [this](const HttpRequest &, const std::map<std::string, std::string> &) {
        std::vector<OperationLog> logs = m_db->listOperationLogs();
        std::vector<std::string> items;
        for (size_t i = 0; i < logs.size(); ++i) {
            items.push_back(operationLogToJson(logs[i]));
        }
        HttpResponse response;
        response.body = ApiResponse::success(json::array(items));
        return response;
    });    router->add("GET", "/admin/system-status", [](const HttpRequest &, const std::map<std::string, std::string> &) {
        std::string status = json::object({
            {"online_user_count", "1"},
            {"active_meeting_count", "0"},
            {"media_stream_count", "0"},
            {"cpu_usage", "0"},
            {"memory_usage", "0"},
            {"network_in_kbps", "0"},
            {"network_out_kbps", "0"}
        });
        HttpResponse response;
        response.body = ApiResponse::success(status);
        return response;
    });
}


HttpResponse AdminModule::updateUserStatus(const HttpRequest &request, long long userId, int status, const std::string &action)
{
    HttpResponse response;
    User user;
    if (!m_db->findUserById(userId, &user)) {
        response.body = ApiResponse::error(20001, "user not found");
        return response;
    }
    if (user.username == "admin" && status != 1) {
        response.body = ApiResponse::error(20007, "admin user cannot be disabled or blacklisted");
        return response;
    }
    user.status = status;
    m_db->updateUser(user);
    if (status != 1 && m_tokens) {
        m_tokens->revokeUserTokens(userId);
    }
    m_db->addOperationLog(request.userId, action, "user", userId, user.username);
    response.body = ApiResponse::success(userToJson(user));
    return response;
}
void OpsModule::registerRoutes(Router *router)
{
    router->add("GET", "/ops/health", [](const HttpRequest &, const std::map<std::string, std::string> &) {
        HttpResponse response;
        response.body = "{\"status\":\"ok\",\"timestamp\":\"\"}";
        return response;
    });
    router->add("GET", "/ops/metrics", [](const HttpRequest &, const std::map<std::string, std::string> &) {
        std::string status = json::object({
            {"online_user_count", "0"},
            {"active_meeting_count", "0"},
            {"media_stream_count", "0"},
            {"cpu_usage", "0"},
            {"memory_usage", "0"},
            {"network_in_kbps", "0"},
            {"network_out_kbps", "0"}
        });
        HttpResponse response;
        response.body = ApiResponse::success(status);
        return response;
    });
}


