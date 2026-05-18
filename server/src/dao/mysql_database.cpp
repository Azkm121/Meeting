#include "mysql_database.h"

#ifdef USE_MYSQL

#include <cstdlib>
#include <sstream>

namespace {
long long toInt64(const char *value)
{
    return value ? std::atoll(value) : 0;
}

int toInt(const char *value)
{
    return value ? std::atoi(value) : 0;
}

std::string toString(const char *value)
{
    return value ? std::string(value) : std::string();
}
}

MySqlDatabase::MySqlDatabase() : m_conn(mysql_init(0))
{
}

MySqlDatabase::~MySqlDatabase()
{
    if (m_conn) {
        mysql_close(m_conn);
        m_conn = 0;
    }
}

bool MySqlDatabase::connect(const std::string &host,
                            int port,
                            const std::string &user,
                            const std::string &password,
                            const std::string &database)
{
    if (!m_conn) {
        m_conn = mysql_init(0);
    }
    if (!mysql_real_connect(m_conn,
                            host.c_str(),
                            user.c_str(),
                            password.c_str(),
                            database.c_str(),
                            static_cast<unsigned int>(port),
                            0,
                            CLIENT_MULTI_STATEMENTS)) {
        m_lastError = mysql_error(m_conn);
        return false;
    }
    mysql_set_character_set(m_conn, "utf8mb4");
    return true;
}

bool MySqlDatabase::connected() const
{
    return m_conn && mysql_ping(m_conn) == 0;
}

std::string MySqlDatabase::lastError() const
{
    return m_lastError;
}

User MySqlDatabase::createUser(const std::string &username,
                               const std::string &passwordHash,
                               const std::string &nickname,
                               const std::string &email)
{
    std::ostringstream sql;
    sql << "INSERT INTO users(username,password_hash,nickname,email,status) VALUES('"
        << escape(username) << "','" << escape(passwordHash) << "','"
        << escape(nickname) << "','" << escape(email) << "',1)";
    execute(sql.str());
    User user;
    findUserById(insertId(), &user);
    return user;
}

bool MySqlDatabase::findUserByUsername(const std::string &username, User *user) const
{
    MYSQL_RES *res = query("SELECT id,username,password_hash,nickname,email,phone,status FROM users WHERE username='" + escape(username) + "' LIMIT 1");
    if (!res) return false;
    MYSQL_ROW row = mysql_fetch_row(res);
    if (!row) {
        mysql_free_result(res);
        return false;
    }
    if (user) *user = rowToUser(row);
    mysql_free_result(res);
    return true;
}

bool MySqlDatabase::findUserById(long long userId, User *user) const
{
    std::ostringstream sql;
    sql << "SELECT id,username,password_hash,nickname,email,phone,status FROM users WHERE id=" << userId << " LIMIT 1";
    MYSQL_RES *res = query(sql.str());
    if (!res) return false;
    MYSQL_ROW row = mysql_fetch_row(res);
    if (!row) {
        mysql_free_result(res);
        return false;
    }
    if (user) *user = rowToUser(row);
    mysql_free_result(res);
    return true;
}

bool MySqlDatabase::updateUser(const User &user)
{
    std::ostringstream sql;
    sql << "UPDATE users SET nickname='" << escape(user.nickname)
        << "',email='" << escape(user.email)
        << "',phone='" << escape(user.phone)
        << "',status=" << user.status
        << " WHERE id=" << user.id;
    return execute(sql.str());
}

std::vector<User> MySqlDatabase::listUsers() const
{
    std::vector<User> users;
    MYSQL_RES *res = query("SELECT id,username,password_hash,nickname,email,phone,status FROM users ORDER BY id");
    if (!res) return users;
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != 0) {
        users.push_back(rowToUser(row));
    }
    mysql_free_result(res);
    return users;
}

Meeting MySqlDatabase::createMeeting(const std::string &title,
                                     const std::string &passwordHash,
                                     bool waitingRoomEnabled,
                                     long long creatorId,
                                     const std::string &scheduledStartTime)
{
    const std::string meetingNo = generateMeetingNo();
    std::ostringstream sql;
    sql << "INSERT INTO meetings(meeting_no,title,creator_id,host_id,status,locked,waiting_room_enabled,password_hash,scheduled_start_time,created_at) VALUES('"
        << escape(meetingNo) << "','" << escape(title) << "',"
        << creatorId << "," << creatorId << ",1,0," << (waitingRoomEnabled ? 1 : 0)
        << ",'" << escape(passwordHash) << "',";
    if (scheduledStartTime.empty()) {
        sql << "NULL";
    } else {
        sql << "'" << escape(scheduledStartTime) << "'";
    }
    sql << ",NOW())";
    execute(sql.str());
    Meeting meeting;
    findMeetingById(insertId(), &meeting);
    return meeting;
}

bool MySqlDatabase::findMeetingByNo(const std::string &meetingNo, Meeting *meeting) const
{
    MYSQL_RES *res = query("SELECT id,meeting_no,title,creator_id,host_id,status,locked,waiting_room_enabled,password_hash,scheduled_start_time,UNIX_TIMESTAMP(created_at) FROM meetings WHERE meeting_no='" + escape(meetingNo) + "' LIMIT 1");
    if (!res) return false;
    MYSQL_ROW row = mysql_fetch_row(res);
    if (!row) {
        mysql_free_result(res);
        return false;
    }
    if (meeting) *meeting = rowToMeeting(row);
    mysql_free_result(res);
    return true;
}

bool MySqlDatabase::findMeetingById(long long meetingId, Meeting *meeting) const
{
    std::ostringstream sql;
    sql << "SELECT id,meeting_no,title,creator_id,host_id,status,locked,waiting_room_enabled,password_hash,scheduled_start_time,UNIX_TIMESTAMP(created_at) FROM meetings WHERE id=" << meetingId << " LIMIT 1";
    MYSQL_RES *res = query(sql.str());
    if (!res) return false;
    MYSQL_ROW row = mysql_fetch_row(res);
    if (!row) {
        mysql_free_result(res);
        return false;
    }
    if (meeting) *meeting = rowToMeeting(row);
    mysql_free_result(res);
    return true;
}

bool MySqlDatabase::updateMeeting(const Meeting &meeting)
{
    std::ostringstream sql;
    sql << "UPDATE meetings SET title='" << escape(meeting.title)
        << "',host_id=" << meeting.hostId
        << ",status=" << meeting.status
        << ",locked=" << (meeting.locked ? 1 : 0)
        << ",waiting_room_enabled=" << (meeting.waitingRoomEnabled ? 1 : 0)
        << ",scheduled_start_time=";
    if (meeting.scheduledStartTime.empty()) sql << "NULL"; else sql << "'" << escape(meeting.scheduledStartTime) << "'";
    sql << " WHERE id=" << meeting.id;
    return execute(sql.str());
}

std::vector<Meeting> MySqlDatabase::listMeetings() const
{
    std::vector<Meeting> meetings;
    MYSQL_RES *res = query("SELECT id,meeting_no,title,creator_id,host_id,status,locked,waiting_room_enabled,password_hash,scheduled_start_time,UNIX_TIMESTAMP(created_at) FROM meetings ORDER BY id DESC");
    if (!res) return meetings;
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != 0) {
        meetings.push_back(rowToMeeting(row));
    }
    mysql_free_result(res);
    return meetings;
}

MeetingMember MySqlDatabase::upsertMember(long long meetingId,
                                          long long userId,
                                          const std::string &nickname,
                                          const std::string &role,
                                          const std::string &status)
{
    std::ostringstream sql;
    sql << "INSERT INTO meeting_members(meeting_id,user_id,nickname,role,status,audio_muted,video_muted,sharing_screen) VALUES("
        << meetingId << "," << userId << ",'" << escape(nickname) << "','"
        << escape(role) << "','" << escape(status)
        << "',0,0,0) ON DUPLICATE KEY UPDATE nickname=VALUES(nickname),role=VALUES(role),status=VALUES(status)";
    execute(sql.str());
    MeetingMember member;
    findMember(meetingId, userId, &member);
    return member;
}

bool MySqlDatabase::findMember(long long meetingId, long long userId, MeetingMember *member) const
{
    std::ostringstream sql;
    sql << "SELECT meeting_id,user_id,nickname,role,status,audio_muted,video_muted,sharing_screen FROM meeting_members WHERE meeting_id=" << meetingId << " AND user_id=" << userId << " LIMIT 1";
    MYSQL_RES *res = query(sql.str());
    if (!res) return false;
    MYSQL_ROW row = mysql_fetch_row(res);
    if (!row) {
        mysql_free_result(res);
        return false;
    }
    if (member) *member = rowToMember(row);
    mysql_free_result(res);
    return true;
}

bool MySqlDatabase::updateMember(const MeetingMember &member)
{
    std::ostringstream sql;
    sql << "UPDATE meeting_members SET role='" << escape(member.role)
        << "',status='" << escape(member.status)
        << "',audio_muted=" << (member.audioMuted ? 1 : 0)
        << ",video_muted=" << (member.videoMuted ? 1 : 0)
        << ",sharing_screen=" << (member.sharingScreen ? 1 : 0)
        << " WHERE meeting_id=" << member.meetingId << " AND user_id=" << member.userId;
    return execute(sql.str());
}

void MySqlDatabase::removeMember(long long meetingId, long long userId)
{
    std::ostringstream sql;
    sql << "DELETE FROM meeting_members WHERE meeting_id=" << meetingId << " AND user_id=" << userId;
    execute(sql.str());
}

std::vector<MeetingMember> MySqlDatabase::listMembers(long long meetingId) const
{
    std::vector<MeetingMember> members;
    std::ostringstream sql;
    sql << "SELECT meeting_id,user_id,nickname,role,status,audio_muted,video_muted,sharing_screen FROM meeting_members WHERE meeting_id=" << meetingId;
    MYSQL_RES *res = query(sql.str());
    if (!res) return members;
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != 0) {
        members.push_back(rowToMember(row));
    }
    mysql_free_result(res);
    return members;
}

int MySqlDatabase::memberCount(long long meetingId) const
{
    std::ostringstream sql;
    sql << "SELECT COUNT(*) FROM meeting_members WHERE meeting_id=" << meetingId;
    MYSQL_RES *res = query(sql.str());
    if (!res) return 0;
    MYSQL_ROW row = mysql_fetch_row(res);
    int count = row ? toInt(row[0]) : 0;
    mysql_free_result(res);
    return count;
}

ChatMessage MySqlDatabase::addChatMessage(long long meetingId,
                                          long long senderId,
                                          const std::string &senderName,
                                          const std::string &content)
{
    std::ostringstream sql;
    sql << "INSERT INTO chat_messages(meeting_id,sender_id,sender_name,content,pinned,created_at) VALUES("
        << meetingId << "," << senderId << ",'" << escape(senderName) << "','"
        << escape(content) << "',0,NOW())";
    execute(sql.str());
    std::vector<ChatMessage> messages = listChatMessages(meetingId);
    return messages.empty() ? ChatMessage() : messages.back();
}

std::vector<ChatMessage> MySqlDatabase::listChatMessages(long long meetingId) const
{
    std::vector<ChatMessage> messages;
    std::ostringstream sql;
    sql << "SELECT id,meeting_id,sender_id,sender_name,content,pinned,UNIX_TIMESTAMP(created_at) FROM chat_messages WHERE meeting_id=" << meetingId << " ORDER BY id";
    MYSQL_RES *res = query(sql.str());
    if (!res) return messages;
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != 0) {
        messages.push_back(rowToChatMessage(row));
    }
    mysql_free_result(res);
    return messages;
}

OperationLog MySqlDatabase::addOperationLog(long long userId,
                                            const std::string &action,
                                            const std::string &targetType,
                                            long long targetId,
                                            const std::string &detail)
{
    std::ostringstream sql;
    sql << "INSERT INTO operation_log(user_id,action,target_type,target_id,detail,created_at) VALUES("
        << userId << ",'" << escape(action) << "','" << escape(targetType) << "',"
        << targetId << ",'" << escape(detail) << "',NOW())";
    execute(sql.str());
    OperationLog log;
    log.id = insertId();
    log.userId = userId;
    log.action = action;
    log.targetType = targetType;
    log.targetId = targetId;
    log.detail = detail;
    log.createdAt = std::time(0);
    return log;
}

std::vector<OperationLog> MySqlDatabase::listOperationLogs() const
{
    std::vector<OperationLog> logs;
    MYSQL_RES *res = query("SELECT id,user_id,action,target_type,target_id,detail,UNIX_TIMESTAMP(created_at) FROM operation_log ORDER BY id DESC LIMIT 200");
    if (!res) return logs;
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != 0) {
        logs.push_back(rowToOperationLog(row));
    }
    mysql_free_result(res);
    return logs;
}

std::string MySqlDatabase::escape(const std::string &value) const
{
    if (!m_conn || value.empty()) {
        return value;
    }
    std::string escaped;
    escaped.resize(value.size() * 2 + 1);
    unsigned long len = mysql_real_escape_string(m_conn, &escaped[0], value.c_str(), static_cast<unsigned long>(value.size()));
    escaped.resize(len);
    return escaped;
}

bool MySqlDatabase::execute(const std::string &sql) const
{
    if (!m_conn || mysql_query(m_conn, sql.c_str()) != 0) {
        m_lastError = m_conn ? mysql_error(m_conn) : "mysql not initialized";
        return false;
    }
    do {
        MYSQL_RES *res = mysql_store_result(m_conn);
        if (res) mysql_free_result(res);
    } while (mysql_next_result(m_conn) == 0);
    return true;
}

MYSQL_RES *MySqlDatabase::query(const std::string &sql) const
{
    if (!m_conn || mysql_query(m_conn, sql.c_str()) != 0) {
        m_lastError = m_conn ? mysql_error(m_conn) : "mysql not initialized";
        return 0;
    }
    return mysql_store_result(m_conn);
}

long long MySqlDatabase::insertId() const
{
    return m_conn ? static_cast<long long>(mysql_insert_id(m_conn)) : 0;
}

std::string MySqlDatabase::generateMeetingNo() const
{
    std::ostringstream oss;
    oss << (800000 + std::time(0) % 100000);
    return oss.str();
}

User MySqlDatabase::rowToUser(MYSQL_ROW row)
{
    User user;
    user.id = toInt64(row[0]);
    user.username = toString(row[1]);
    user.passwordHash = toString(row[2]);
    user.nickname = toString(row[3]);
    user.email = toString(row[4]);
    user.phone = toString(row[5]);
    user.status = toInt(row[6]);
    return user;
}

Meeting MySqlDatabase::rowToMeeting(MYSQL_ROW row)
{
    Meeting meeting;
    meeting.id = toInt64(row[0]);
    meeting.meetingNo = toString(row[1]);
    meeting.title = toString(row[2]);
    meeting.creatorId = toInt64(row[3]);
    meeting.hostId = toInt64(row[4]);
    meeting.status = toInt(row[5]);
    meeting.locked = toInt(row[6]) != 0;
    meeting.waitingRoomEnabled = toInt(row[7]) != 0;
    meeting.passwordHash = toString(row[8]);
    meeting.scheduledStartTime = toString(row[9]);
    meeting.createdAt = static_cast<std::time_t>(toInt64(row[10]));
    return meeting;
}

MeetingMember MySqlDatabase::rowToMember(MYSQL_ROW row)
{
    MeetingMember member;
    member.meetingId = toInt64(row[0]);
    member.userId = toInt64(row[1]);
    member.nickname = toString(row[2]);
    member.role = toString(row[3]);
    member.status = toString(row[4]);
    member.audioMuted = toInt(row[5]) != 0;
    member.videoMuted = toInt(row[6]) != 0;
    member.sharingScreen = toInt(row[7]) != 0;
    return member;
}

ChatMessage MySqlDatabase::rowToChatMessage(MYSQL_ROW row)
{
    ChatMessage message;
    message.id = toInt64(row[0]);
    message.meetingId = toInt64(row[1]);
    message.senderId = toInt64(row[2]);
    message.senderName = toString(row[3]);
    message.content = toString(row[4]);
    message.pinned = toInt(row[5]) != 0;
    message.createdAt = static_cast<std::time_t>(toInt64(row[6]));
    return message;
}

OperationLog MySqlDatabase::rowToOperationLog(MYSQL_ROW row)
{
    OperationLog log;
    log.id = toInt64(row[0]);
    log.userId = toInt64(row[1]);
    log.action = toString(row[2]);
    log.targetType = toString(row[3]);
    log.targetId = toInt64(row[4]);
    log.detail = toString(row[5]);
    log.createdAt = static_cast<std::time_t>(toInt64(row[6]));
    return log;
}

#endif
