#ifndef JSON_H
#define JSON_H

#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace json {

std::string escape(const std::string &value);
std::string quote(const std::string &value);
std::string object(const std::vector<std::pair<std::string, std::string> > &fields);
std::string array(const std::vector<std::string> &items);

std::map<std::string, std::string> parseFlatObject(const std::string &body);

template <typename T>
std::string number(T value)
{
    std::ostringstream oss;
    oss << value;
    return oss.str();
}

std::string boolean(bool value);
std::string nullValue();

} // namespace json

#endif
