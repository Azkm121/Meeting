#include "api_response.h"

#include "json.h"

std::string ApiResponse::success(const std::string &dataJson)
{
    return json::object({
        {"code", "0"},
        {"message", json::quote("ok")},
        {"data", dataJson}
    });
}

std::string ApiResponse::error(int code, const std::string &message)
{
    return json::object({
        {"code", json::number(code)},
        {"message", json::quote(message)},
        {"data", json::nullValue()}
    });
}

std::string ApiResponse::page(const std::string &dataJson, int page, int pageSize, int total)
{
    return json::object({
        {"code", "0"},
        {"message", json::quote("ok")},
        {"page", json::number(page)},
        {"page_size", json::number(pageSize)},
        {"total", json::number(total)},
        {"data", dataJson}
    });
}
