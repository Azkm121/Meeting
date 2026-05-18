#include "collaboration_modules.h"

#include <cstdlib>
#include <sstream>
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
        User user;
        m_db->findUserById(req.userId, &user);
        MeetingFileRecord file = m_db->addFile(meetingId,
                                               req.userId,
                                               user.nickname,
                                               "uploaded.bin",
                                               static_cast<long long>(req.body.size()),
                                               "application/octet-stream");
        HttpResponse response;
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
        response.headers["Content-Disposition"] = "attachment; filename=\"" + file.fileName + "\"";
        response.body = "";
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
        m_db->saveMinutes(std::atoll(p.at("meeting_id").c_str()), req.userId, body["summary"], body["conclusion"]);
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

AdminModule::AdminModule(InMemoryDatabase *db) : m_db(db) {}

void AdminModule::registerRoutes(Router *router)
{
    router->add("GET", "/admin/online-users", [this](const HttpRequest &, const std::map<std::string, std::string> &) {
        std::vector<User> users = m_db->listUsers();
        std::vector<std::string> items;
        for (size_t i = 0; i < users.size(); ++i) {
            items.push_back(userToJson(users[i]));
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
    router->add("GET", "/admin/system-status", [](const HttpRequest &, const std::map<std::string, std::string> &) {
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
