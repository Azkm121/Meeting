#ifndef API_RESPONSE_H
#define API_RESPONSE_H

#include <string>

class ApiResponse
{
public:
    static std::string success(const std::string &dataJson = "null");
    static std::string error(int code, const std::string &message);
    static std::string page(const std::string &dataJson, int page, int pageSize, int total);
};

#endif
