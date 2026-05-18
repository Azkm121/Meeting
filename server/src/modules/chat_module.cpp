#include "chat_module.h"

#include <cstdlib>
#include "api_response.h"
#include "json.h"
#include "serializers.h"

ChatModule::ChatModule(InMemoryDatabase *db) : m_db(db)
{
}

void ChatModule::registerRoutes(Router *router)
{
    router->add("GET", "/meetings/{meeting_id}/messages", [this](const HttpRequest &, const std::map<std::string, std::string> &p) {
        return listMessages(std::atoll(p.at("meeting_id").c_str()));
    });
    router->add("POST", "/meetings/{meeting_id}/messages", [this](const HttpRequest &req, const std::map<std::string, std::string> &p) {
        return sendMessage(req, std::atoll(p.at("meeting_id").c_str()));
    });
    router->add("POST", "/meetings/{meeting_id}/messages/{message_id}/pin", [this](const HttpRequest &, const std::map<std::string, std::string> &p) {
        return pinMessage(std::atoll(p.at("meeting_id").c_str()), std::atoll(p.at("message_id").c_str()));
    });
}

HttpResponse ChatModule::listMessages(long long meetingId)
{
    std::vector<ChatMessage> messages = m_db->listChatMessages(meetingId);
    std::vector<std::string> items;
    for (size_t i = 0; i < messages.size(); ++i) {
        items.push_back(chatMessageToJson(messages[i]));
    }
    HttpResponse response;
    response.body = ApiResponse::page(json::array(items), 1, 50, static_cast<int>(items.size()));
    return response;
}

HttpResponse ChatModule::sendMessage(const HttpRequest &request, long long meetingId)
{
    HttpResponse response;
    User user;
    if (!m_db->findUserById(request.userId, &user)) {
        response.body = ApiResponse::error(20001, "user not found");
        return response;
    }
    std::map<std::string, std::string> body = json::parseFlatObject(request.body);
    if (body["content"].empty()) {
        response.body = ApiResponse::error(10001, "content required");
        return response;
    }
    ChatMessage message = m_db->addChatMessage(meetingId, request.userId, user.nickname, body["content"]);
    response.body = ApiResponse::success(chatMessageToJson(message));
    return response;
}

HttpResponse ChatModule::pinMessage(long long meetingId, long long messageId)
{
    HttpResponse response;
    response.body = ApiResponse::success();
    return response;
}
