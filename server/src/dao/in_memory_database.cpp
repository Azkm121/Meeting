#include "in_memory_database.h"

#include <cstdlib>
#include <sstream>

InMemoryDatabase::InMemoryDatabase()
    : m_nextUserId(1000),
      m_nextMeetingId(1),
      m_nextMessageId(1),
      m_nextFileId(1),
      m_nextVoteId(1),
      m_nextVoteOptionId(1),
      m_nextMinutesId(1),
      m_nextTodoId(1),
      m_nextLogId(1)
{
        createUser("admin", "admin123", "Admin", "admin@example.com");
}

User InMemoryDatabase::createUser(const std::string &username,
                                  const std::string &passwordHash,
                                  const std::string &nickname,
                                  const std::string &email)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    User user;
    user.id = m_nextUserId++;
    user.username = username;
    user.passwordHash = passwordHash;
    user.nickname = nickname;
    user.email = email;
    user.phone = "";
    user.status = 1;
    m_users[user.id] = user;
    m_userByName[user.username] = user.id;
    return user;
}

bool InMemoryDatabase::findUserByUsername(const std::string &username, User *user) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::map<std::string, long long>::const_iterator it = m_userByName.find(username);
    if (it == m_userByName.end()) {
        return false;
    }
    if (user) {
        *user = m_users.find(it->second)->second;
    }
    return true;
}

bool InMemoryDatabase::findUserById(long long userId, User *user) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::map<long long, User>::const_iterator it = m_users.find(userId);
    if (it == m_users.end()) {
        return false;
    }
    if (user) {
        *user = it->second;
    }
    return true;
}

bool InMemoryDatabase::updateUser(const User &user)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_users.find(user.id) == m_users.end()) {
        return false;
    }
    m_users[user.id] = user;
    return true;
}

std::vector<User> InMemoryDatabase::listUsers() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<User> users;
    for (std::map<long long, User>::const_iterator it = m_users.begin(); it != m_users.end(); ++it) {
        users.push_back(it->second);
    }
    return users;
}

Meeting InMemoryDatabase::createMeeting(const std::string &title,
                                        const std::string &passwordHash,
                                        bool waitingRoomEnabled,
                                        long long creatorId,
                                        const std::string &scheduledStartTime)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    Meeting meeting;
    meeting.id = m_nextMeetingId++;
    meeting.meetingNo = generateMeetingNo();
    meeting.title = title;
    meeting.creatorId = creatorId;
    meeting.hostId = creatorId;
    meeting.status = 1;
    meeting.locked = false;
    meeting.waitingRoomEnabled = waitingRoomEnabled;
    meeting.passwordHash = passwordHash;
    meeting.scheduledStartTime = scheduledStartTime;
    meeting.createdAt = std::time(0);
    m_meetings[meeting.id] = meeting;
    m_meetingByNo[meeting.meetingNo] = meeting.id;
    return meeting;
}

bool InMemoryDatabase::findMeetingByNo(const std::string &meetingNo, Meeting *meeting) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::map<std::string, long long>::const_iterator it = m_meetingByNo.find(meetingNo);
    if (it == m_meetingByNo.end()) {
        return false;
    }
    if (meeting) {
        *meeting = m_meetings.find(it->second)->second;
    }
    return true;
}

bool InMemoryDatabase::findMeetingById(long long meetingId, Meeting *meeting) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::map<long long, Meeting>::const_iterator it = m_meetings.find(meetingId);
    if (it == m_meetings.end()) {
        return false;
    }
    if (meeting) {
        *meeting = it->second;
    }
    return true;
}

bool InMemoryDatabase::updateMeeting(const Meeting &meeting)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_meetings.find(meeting.id) == m_meetings.end()) {
        return false;
    }
    m_meetings[meeting.id] = meeting;
    m_meetingByNo[meeting.meetingNo] = meeting.id;
    return true;
}

std::vector<Meeting> InMemoryDatabase::listMeetings() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<Meeting> meetings;
    for (std::map<long long, Meeting>::const_iterator it = m_meetings.begin(); it != m_meetings.end(); ++it) {
        meetings.push_back(it->second);
    }
    return meetings;
}

MeetingMember InMemoryDatabase::upsertMember(long long meetingId,
                                             long long userId,
                                             const std::string &nickname,
                                             const std::string &role,
                                             const std::string &status)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    MeetingMember member;
    member.meetingId = meetingId;
    member.userId = userId;
    member.nickname = nickname;
    member.role = role;
    member.status = status;
    member.audioMuted = false;
    member.videoMuted = false;
    member.sharingScreen = false;
    m_members[std::to_string(meetingId) + ":" + std::to_string(userId)] = member;
    return member;
}

bool InMemoryDatabase::findMember(long long meetingId, long long userId, MeetingMember *member) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::string key = std::to_string(meetingId) + ":" + std::to_string(userId);
    std::map<std::string, MeetingMember>::const_iterator it = m_members.find(key);
    if (it == m_members.end()) {
        return false;
    }
    if (member) {
        *member = it->second;
    }
    return true;
}

bool InMemoryDatabase::updateMember(const MeetingMember &member)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::string key = std::to_string(member.meetingId) + ":" + std::to_string(member.userId);
    if (m_members.find(key) == m_members.end()) {
        return false;
    }
    m_members[key] = member;
    return true;
}

void InMemoryDatabase::removeMember(long long meetingId, long long userId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_members.erase(std::to_string(meetingId) + ":" + std::to_string(userId));
}

std::vector<MeetingMember> InMemoryDatabase::listMembers(long long meetingId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<MeetingMember> members;
    for (std::map<std::string, MeetingMember>::const_iterator it = m_members.begin(); it != m_members.end(); ++it) {
        if (it->second.meetingId == meetingId && it->second.status == "online") {
            members.push_back(it->second);
        }
    }
    return members;
}

int InMemoryDatabase::memberCount(long long meetingId) const
{
    return static_cast<int>(listMembers(meetingId).size());
}

WaitingRoomEntry InMemoryDatabase::addWaitingRoomEntry(long long meetingId, long long userId, const std::string &nickname)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    WaitingRoomEntry entry;
    entry.meetingId = meetingId;
    entry.userId = userId;
    entry.nickname = nickname;
    entry.status = "waiting";
    entry.createdAt = std::time(0);
    m_waitingRoom[std::to_string(meetingId) + ":" + std::to_string(userId)] = entry;
    return entry;
}

std::vector<WaitingRoomEntry> InMemoryDatabase::listWaitingRoom(long long meetingId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<WaitingRoomEntry> entries;
    for (std::map<std::string, WaitingRoomEntry>::const_iterator it = m_waitingRoom.begin(); it != m_waitingRoom.end(); ++it) {
        if (it->second.meetingId == meetingId && it->second.status == "waiting") {
            entries.push_back(it->second);
        }
    }
    return entries;
}

bool InMemoryDatabase::approveWaitingRoomEntry(long long meetingId, long long userId, WaitingRoomEntry *entry)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const std::string key = std::to_string(meetingId) + ":" + std::to_string(userId);
    std::map<std::string, WaitingRoomEntry>::iterator it = m_waitingRoom.find(key);
    if (it == m_waitingRoom.end()) {
        return false;
    }
    it->second.status = "approved";
    if (entry) {
        *entry = it->second;
    }
    m_waitingRoom.erase(it);
    return true;
}

void InMemoryDatabase::removeWaitingRoomEntry(long long meetingId, long long userId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_waitingRoom.erase(std::to_string(meetingId) + ":" + std::to_string(userId));
}

ChatMessage InMemoryDatabase::addChatMessage(long long meetingId,
                                             long long senderId,
                                             const std::string &senderName,
                                             const std::string &content)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    ChatMessage message;
    message.id = m_nextMessageId++;
    message.meetingId = meetingId;
    message.senderId = senderId;
    message.senderName = senderName;
    message.content = content;
    message.pinned = false;
    message.createdAt = std::time(0);
    m_messages.push_back(message);
    return message;
}

std::vector<ChatMessage> InMemoryDatabase::listChatMessages(long long meetingId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<ChatMessage> messages;
    for (size_t i = 0; i < m_messages.size(); ++i) {
        if (m_messages[i].meetingId == meetingId) {
            messages.push_back(m_messages[i]);
        }
    }
    return messages;
}

MeetingFileRecord InMemoryDatabase::addFile(long long meetingId,
                                            long long uploaderId,
                                            const std::string &uploaderName,
                                            const std::string &fileName,
                                            long long fileSize,
                                            const std::string &fileType,
                                            const std::string &storagePath)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    MeetingFileRecord file;
    file.id = m_nextFileId++;
    file.meetingId = meetingId;
    file.uploaderId = uploaderId;
    file.uploaderName = uploaderName;
    file.fileName = fileName;
    file.fileSize = fileSize;
    file.fileType = fileType;
    file.md5 = "";
    file.createdAt = std::time(0);
    m_files[file.id] = file;
    return file;
}

std::vector<MeetingFileRecord> InMemoryDatabase::listFiles(long long meetingId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<MeetingFileRecord> files;
    for (std::map<long long, MeetingFileRecord>::const_iterator it = m_files.begin(); it != m_files.end(); ++it) {
        if (it->second.meetingId == meetingId) {
            files.push_back(it->second);
        }
    }
    return files;
}

bool InMemoryDatabase::findFile(long long fileId, MeetingFileRecord *file) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::map<long long, MeetingFileRecord>::const_iterator it = m_files.find(fileId);
    if (it == m_files.end()) {
        return false;
    }
    if (file) {
        *file = it->second;
    }
    return true;
}

Vote InMemoryDatabase::createVote(long long meetingId,
                                  long long creatorId,
                                  const std::string &title,
                                  const std::vector<std::string> &options,
                                  bool multiple,
                                  bool anonymous)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    Vote vote;
    vote.id = m_nextVoteId++;
    vote.meetingId = meetingId;
    vote.creatorId = creatorId;
    vote.title = title;
    vote.multiple = multiple;
    vote.anonymous = anonymous;
    vote.open = true;
    vote.createdAt = std::time(0);
    for (size_t i = 0; i < options.size(); ++i) {
        VoteOption option;
        option.id = m_nextVoteOptionId++;
        option.text = options[i];
        vote.options.push_back(option);
    }
    m_votes[vote.id] = vote;
    return vote;
}

std::vector<Vote> InMemoryDatabase::listVotes(long long meetingId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<Vote> votes;
    for (std::map<long long, Vote>::const_iterator it = m_votes.begin(); it != m_votes.end(); ++it) {
        if (it->second.meetingId == meetingId) {
            votes.push_back(it->second);
        }
    }
    return votes;
}

bool InMemoryDatabase::findVote(long long voteId, Vote *vote) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::map<long long, Vote>::const_iterator it = m_votes.find(voteId);
    if (it == m_votes.end()) {
        return false;
    }
    if (vote) {
        *vote = it->second;
    }
    return true;
}

bool InMemoryDatabase::submitVote(long long voteId, long long userId, const std::vector<long long> &optionIds)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::map<long long, Vote>::iterator it = m_votes.find(voteId);
    if (it == m_votes.end() || !it->second.open) {
        return false;
    }
    for (size_t i = 0; i < it->second.records.size(); ++i) {
        if (it->second.records[i].userId == userId) {
            it->second.records[i].optionIds = optionIds;
            return true;
        }
    }
    VoteRecord record;
    record.userId = userId;
    record.optionIds = optionIds;
    it->second.records.push_back(record);
    return true;
}

bool InMemoryDatabase::closeVote(long long voteId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::map<long long, Vote>::iterator it = m_votes.find(voteId);
    if (it == m_votes.end()) {
        return false;
    }
    it->second.open = false;
    return true;
}

MeetingMinutes InMemoryDatabase::saveMinutes(long long meetingId,
                                             long long editorId,
                                             const std::string &summary,
                                             const std::string &conclusion)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    MeetingMinutes minutes;
    std::map<long long, MeetingMinutes>::iterator it = m_minutesByMeeting.find(meetingId);
    if (it != m_minutesByMeeting.end()) {
        minutes = it->second;
    } else {
        minutes.id = m_nextMinutesId++;
        minutes.meetingId = meetingId;
    }
    minutes.editorId = editorId;
    minutes.summary = summary;
    minutes.conclusion = conclusion;
    minutes.updatedAt = std::time(0);
    m_minutesByMeeting[meetingId] = minutes;
    return minutes;
}

MeetingMinutes InMemoryDatabase::getMinutes(long long meetingId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::map<long long, MeetingMinutes>::const_iterator it = m_minutesByMeeting.find(meetingId);
    if (it != m_minutesByMeeting.end()) {
        return it->second;
    }
    MeetingMinutes minutes;
    minutes.id = 0;
    minutes.meetingId = meetingId;
    minutes.editorId = 0;
    minutes.summary = "";
    minutes.conclusion = "";
    minutes.updatedAt = 0;
    return minutes;
}

MeetingTodo InMemoryDatabase::createTodo(long long meetingId,
                                         const std::string &title,
                                         long long assigneeId,
                                         const std::string &assigneeName,
                                         const std::string &deadline)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    MeetingTodo todo;
    todo.id = m_nextTodoId++;
    todo.meetingId = meetingId;
    todo.title = title;
    todo.assigneeId = assigneeId;
    todo.assigneeName = assigneeName;
    todo.deadline = deadline;
    todo.status = 0;
    todo.createdAt = std::time(0);
    m_todos[todo.id] = todo;
    return todo;
}

std::vector<MeetingTodo> InMemoryDatabase::listTodos(long long meetingId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<MeetingTodo> todos;
    for (std::map<long long, MeetingTodo>::const_iterator it = m_todos.begin(); it != m_todos.end(); ++it) {
        if (it->second.meetingId == meetingId) {
            todos.push_back(it->second);
        }
    }
    return todos;
}

OperationLog InMemoryDatabase::addOperationLog(long long userId,
                                               const std::string &action,
                                               const std::string &targetType,
                                               long long targetId,
                                               const std::string &detail)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    OperationLog log;
    log.id = m_nextLogId++;
    log.userId = userId;
    log.action = action;
    log.targetType = targetType;
    log.targetId = targetId;
    log.detail = detail;
    log.createdAt = std::time(0);
    m_operationLogs.push_back(log);
    return log;
}

std::vector<OperationLog> InMemoryDatabase::listOperationLogs() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_operationLogs;
}
bool InMemoryDatabase::updateTodo(long long todoId,
                                  const std::string &title,
                                  long long assigneeId,
                                  const std::string &assigneeName,
                                  const std::string &deadline,
                                  int status)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::map<long long, MeetingTodo>::iterator it = m_todos.find(todoId);
    if (it == m_todos.end()) {
        return false;
    }
    if (!title.empty()) it->second.title = title;
    if (assigneeId > 0) it->second.assigneeId = assigneeId;
    if (!assigneeName.empty()) it->second.assigneeName = assigneeName;
    if (!deadline.empty()) it->second.deadline = deadline;
    if (status >= 0) it->second.status = status;
    return true;
}

std::string InMemoryDatabase::generateMeetingNo()
{
    std::ostringstream oss;
    oss << (800000 + m_nextMeetingId);
    return oss.str();
}

