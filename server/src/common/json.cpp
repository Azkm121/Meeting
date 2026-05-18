#include "json.h"

#include <cctype>

namespace json {

std::string escape(const std::string &value)
{
    std::string out;
    for (size_t i = 0; i < value.size(); ++i) {
        const char c = value[i];
        switch (c) {
        case '\\': out += "\\\\"; break;
        case '"': out += "\\\""; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default: out += c; break;
        }
    }
    return out;
}

std::string quote(const std::string &value)
{
    return "\"" + escape(value) + "\"";
}

std::string object(const std::vector<std::pair<std::string, std::string> > &fields)
{
    std::string out = "{";
    for (size_t i = 0; i < fields.size(); ++i) {
        if (i > 0) {
            out += ",";
        }
        out += quote(fields[i].first);
        out += ":";
        out += fields[i].second;
    }
    out += "}";
    return out;
}

std::string array(const std::vector<std::string> &items)
{
    std::string out = "[";
    for (size_t i = 0; i < items.size(); ++i) {
        if (i > 0) {
            out += ",";
        }
        out += items[i];
    }
    out += "]";
    return out;
}

static void skipSpace(const std::string &s, size_t *i)
{
    while (*i < s.size() && std::isspace(static_cast<unsigned char>(s[*i]))) {
        ++(*i);
    }
}

static std::string parseString(const std::string &s, size_t *i)
{
    std::string out;
    if (*i >= s.size() || s[*i] != '"') {
        return out;
    }
    ++(*i);
    while (*i < s.size()) {
        char c = s[*i];
        ++(*i);
        if (c == '"') {
            break;
        }
        if (c == '\\' && *i < s.size()) {
            char n = s[*i];
            ++(*i);
            if (n == 'n') out += '\n';
            else if (n == 'r') out += '\r';
            else if (n == 't') out += '\t';
            else out += n;
        } else {
            out += c;
        }
    }
    return out;
}

static std::string parsePrimitive(const std::string &s, size_t *i)
{
    size_t start = *i;
    int squareDepth = 0;
    int objectDepth = 0;
    bool inString = false;
    while (*i < s.size()) {
        char c = s[*i];
        if (c == '"' && (*i == 0 || s[*i - 1] != '\\')) {
            inString = !inString;
        }
        if (!inString) {
            if (c == '[') ++squareDepth;
            if (c == ']') --squareDepth;
            if (c == '{') ++objectDepth;
            if (c == '}') {
                if (objectDepth == 0 && squareDepth == 0) {
                    break;
                }
                --objectDepth;
            }
            if (c == ',' && squareDepth == 0 && objectDepth == 0) {
                break;
            }
        }
        ++(*i);
    }
    size_t end = *i;
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

std::map<std::string, std::string> parseFlatObject(const std::string &body)
{
    std::map<std::string, std::string> result;
    size_t i = 0;
    skipSpace(body, &i);
    if (i >= body.size() || body[i] != '{') {
        return result;
    }
    ++i;
    while (i < body.size()) {
        skipSpace(body, &i);
        if (i < body.size() && body[i] == '}') {
            break;
        }
        std::string key = parseString(body, &i);
        skipSpace(body, &i);
        if (i >= body.size() || body[i] != ':') {
            break;
        }
        ++i;
        skipSpace(body, &i);
        std::string value;
        if (i < body.size() && body[i] == '"') {
            value = parseString(body, &i);
        } else {
            value = parsePrimitive(body, &i);
        }
        result[key] = value;
        skipSpace(body, &i);
        if (i < body.size() && body[i] == ',') {
            ++i;
        }
    }
    return result;
}

std::string boolean(bool value)
{
    return value ? "true" : "false";
}

std::string nullValue()
{
    return "null";
}

} // namespace json
