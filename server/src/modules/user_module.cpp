#include "user_module.h"

#include "api_response.h"
#include "json.h"
#include "serializers.h"

UserModule::UserModule(InMemoryDatabase *db, PasswordHasher *hasher)
    : m_db(db), m_hasher(hasher)
{
}

void UserModule::registerRoutes(Router *router)
{
    router->add("GET", "/users/me", [this](const HttpRequest &req, const std::map<std::string, std::string> &) {
        return getMe(req);
    });
    router->add("PUT", "/users/me", [this](const HttpRequest &req, const std::map<std::string, std::string> &) {
        return updateMe(req);
    });
    router->add("PUT", "/users/me/password", [this](const HttpRequest &req, const std::map<std::string, std::string> &) {
        return changePassword(req);
    });
}

HttpResponse UserModule::getMe(const HttpRequest &request)
{
    HttpResponse response;
    User user;
    if (!m_db->findUserById(request.userId, &user)) {
        response.body = ApiResponse::error(20001, "user not found");
        return response;
    }
    response.body = ApiResponse::success(userToJson(user));
    return response;
}

HttpResponse UserModule::updateMe(const HttpRequest &request)
{
    HttpResponse response;
    User user;
    if (!m_db->findUserById(request.userId, &user)) {
        response.body = ApiResponse::error(20001, "user not found");
        return response;
    }
    std::map<std::string, std::string> body = json::parseFlatObject(request.body);
    if (!body["nickname"].empty()) user.nickname = body["nickname"];
    if (!body["email"].empty()) user.email = body["email"];
    if (!body["phone"].empty()) user.phone = body["phone"];
    m_db->updateUser(user);
    response.body = ApiResponse::success();
    return response;
}

HttpResponse UserModule::changePassword(const HttpRequest &request)
{
    HttpResponse response;
    User user;
    if (!m_db->findUserById(request.userId, &user)) {
        response.body = ApiResponse::error(20001, "user not found");
        return response;
    }
    std::map<std::string, std::string> body = json::parseFlatObject(request.body);
    if (!m_hasher->verify(body["old_password"], user.passwordHash)) {
        response.body = ApiResponse::error(20002, "bad password");
        return response;
    }
    user.passwordHash = m_hasher->hash(body["new_password"]);
    m_db->updateUser(user);
    response.body = ApiResponse::success();
    return response;
}
