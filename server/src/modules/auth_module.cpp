#include "auth_module.h"

#include "api_response.h"
#include "json.h"
#include "serializers.h"

AuthModule::AuthModule(InMemoryDatabase *db, PasswordHasher *hasher, TokenManager *tokens)
    : m_db(db), m_hasher(hasher), m_tokens(tokens), m_allowDuplicateLogin(false)
{
}

void AuthModule::setAllowDuplicateLogin(bool allowed)
{
    m_allowDuplicateLogin = allowed;
}

void AuthModule::registerRoutes(Router *router)
{
    router->add("POST", "/auth/register", [this](const HttpRequest &req, const std::map<std::string, std::string> &) {
        return registerUser(req);
    });
    router->add("POST", "/auth/login", [this](const HttpRequest &req, const std::map<std::string, std::string> &) {
        return login(req);
    });
    router->add("POST", "/auth/logout", [this](const HttpRequest &req, const std::map<std::string, std::string> &) {
        return logout(req);
    });
    router->add("POST", "/auth/token/refresh", [this](const HttpRequest &req, const std::map<std::string, std::string> &) {
        return refreshToken(req);
    });
}

HttpResponse AuthModule::registerUser(const HttpRequest &request)
{
    std::map<std::string, std::string> body = json::parseFlatObject(request.body);
    HttpResponse response;
    const std::string username = body["username"];
    const std::string password = body["password"];
    const std::string nickname = body["nickname"];
    if (username.empty() || password.empty() || nickname.empty()) {
        response.body = ApiResponse::error(10001, "username/password/nickname required");
        return response;
    }
    User existing;
    if (m_db->findUserByUsername(username, &existing)) {
        response.body = ApiResponse::error(20003, "user exists");
        return response;
    }
    User user = m_db->createUser(username, m_hasher->hash(password), nickname, body["email"]);
    response.body = ApiResponse::success(userToJson(user));
    return response;
}

HttpResponse AuthModule::login(const HttpRequest &request)
{
    std::map<std::string, std::string> body = json::parseFlatObject(request.body);
    HttpResponse response;
    User user;
    if (!m_db->findUserByUsername(body["username"], &user)) {
        response.body = ApiResponse::error(20001, "user not found");
        return response;
    }
    if (!m_hasher->verify(body["password"], user.passwordHash)) {
        response.body = ApiResponse::error(20002, "bad password");
        return response;
    }

    if (user.status == 2) {
        response.body = ApiResponse::error(20004, "user is blacklisted");
        return response;
    }
    if (user.status == 0) {
        response.body = ApiResponse::error(20005, "user is disabled");
        return response;
    }
    if (!m_allowDuplicateLogin && m_tokens->isOnline(user.id)) {
        response.body = ApiResponse::error(20006, "user already logged in");
        return response;
    }
    m_tokens->markOnline(user.id);
    const std::string access = m_tokens->issueAccessToken(user.id);
    const std::string refresh = m_tokens->issueRefreshToken(user.id);
    std::string signaling = json::object({
        {"protocol", json::quote("tcp")},
        {"host", json::quote("127.0.0.1")},
        {"port", "9001"},
        {"path", json::quote("")}
    });
    std::string data = json::object({
        {"access_token", json::quote(access)},
        {"refresh_token", json::quote(refresh)},
        {"expires_in", "7200"},
        {"user", userToJson(user)},
        {"signaling_server", signaling}
    });
    response.body = ApiResponse::success(data);
    return response;
}

HttpResponse AuthModule::logout(const HttpRequest &request)
{
    m_tokens->revoke(request.token);
    if (request.userId > 0) {
        m_tokens->markOffline(request.userId);
    }
    HttpResponse response;
    response.body = ApiResponse::success();
    return response;
}

HttpResponse AuthModule::refreshToken(const HttpRequest &request)
{
    HttpResponse response;
    std::map<std::string, std::string> body = json::parseFlatObject(request.body);
    long long userId = 0;
    if (!m_tokens->verifyAccessToken(body["refresh_token"], &userId)) {
        response.body = ApiResponse::error(10003, "invalid refresh token");
        return response;
    }
    std::string data = json::object({
        {"access_token", json::quote(m_tokens->issueAccessToken(userId))},
        {"refresh_token", json::quote(m_tokens->issueRefreshToken(userId))},
        {"expires_in", "7200"}
    });
    response.body = ApiResponse::success(data);
    return response;
}
