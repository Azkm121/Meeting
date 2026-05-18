#ifndef MYSQL_DATABASE_H
#define MYSQL_DATABASE_H

#include <string>
#include <vector>
#include "types.h"

#ifdef USE_MYSQL
#include <mysql/mysql.h>

class MySqlDatabase
{
public:
    MySqlDatabase();
    ~MySqlDatabase();

    bool connect(const std::string &host,
                 int port,
                 const std::string &user,
                 const std::string &password,
                 const std::string &database);
    bool connected() const;
    std::string lastError() const;

    User createUser(const std::string &username,
                    const std::string &passwordHash,
                    const std::string &nickname,
                    const std::string &email);
    bool findUserByUsername(const std::string &username, User *user) const;
    bool findUserById(long long userId, User *user) const;
    bool updateUser(const User &user);
    std::vector<User> listUsers() const;

    Meeting createMeeting(const std::string &title,
                          const std::string &passwordHash,
                          bool waitingRoomEnabled,
                          long long creatorId,
                          const std::string &scheduledStartTime = std::string());
    bool findMeetingByNo(const std::string &meetingNo, Meeting *meeting) const;
    bool findMeetingById(long long meetingId, Meeting *meeting) const;
    bool updateMeeting(const Meeting &meeting);
    std::vector<Meeting> listMeetings() const;

    MeetingMember upsertMember(long long meetingId,
                               long long userId,
                               const std::string &nickname,
                               const std::string &role,
                               const std::string &status);
    bool findMember(long long meetingId, long long userId, MeetingMember *member) const;
    bool updateMember(const MeetingMember &member);
    void removeMember(long long meetingId, long long userId);
    std::vector<MeetingMember> listMembers(long long meetingId) const;
    int memberCount(long long meetingId) const;

    ChatMessage addChatMessage(long long meetingId,
                               long long senderId,
                               const std::string &senderName,
                               const std::string &content);
    std::vector<ChatMessage> listChatMessages(long long meetingId) const;

    OperationLog addOperationLog(long long userId,
                                 const std::string &action,
                                 const std::string &targetType,
                                 long long targetId,
                                 const std::string &detail);
    std::vector<OperationLog> listOperationLogs() const;

private:
    std::string escape(const std::string &value) const;
    bool execute(const std::string &sql) const;
    MYSQL_RES *query(const std::string &sql) const;
    long long insertId() const;
    std::string generateMeetingNo() const;

    static User rowToUser(MYSQL_ROW row);
    static Meeting rowToMeeting(MYSQL_ROW row);
    static MeetingMember rowToMember(MYSQL_ROW row);
    static ChatMessage rowToChatMessage(MYSQL_ROW row);
    static OperationLog rowToOperationLog(MYSQL_ROW row);

private:
    MYSQL *m_conn;
    mutable std::string m_lastError;
};

#endif

#endif
