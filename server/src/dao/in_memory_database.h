#ifndef IN_MEMORY_DATABASE_H
#define IN_MEMORY_DATABASE_H

#include <map>
#include <mutex>
#include <string>
#include <vector>
#include "types.h"

class InMemoryDatabase
{
public:
    InMemoryDatabase();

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

    WaitingRoomEntry addWaitingRoomEntry(long long meetingId, long long userId, const std::string &nickname);
    std::vector<WaitingRoomEntry> listWaitingRoom(long long meetingId) const;
    bool approveWaitingRoomEntry(long long meetingId, long long userId, WaitingRoomEntry *entry);
    void removeWaitingRoomEntry(long long meetingId, long long userId);

    ChatMessage addChatMessage(long long meetingId,
                               long long senderId,
                               const std::string &senderName,
                               const std::string &content);
    std::vector<ChatMessage> listChatMessages(long long meetingId) const;

    MeetingFileRecord addFile(long long meetingId,
                              long long uploaderId,
                              const std::string &uploaderName,
                              const std::string &fileName,
                              long long fileSize,
                              const std::string &fileType,
                              const std::string &storagePath = std::string());
    std::vector<MeetingFileRecord> listFiles(long long meetingId) const;
    bool findFile(long long fileId, MeetingFileRecord *file) const;

    Vote createVote(long long meetingId,
                    long long creatorId,
                    const std::string &title,
                    const std::vector<std::string> &options,
                    bool multiple,
                    bool anonymous);
    std::vector<Vote> listVotes(long long meetingId) const;
    bool findVote(long long voteId, Vote *vote) const;
    bool submitVote(long long voteId, long long userId, const std::vector<long long> &optionIds);
    bool closeVote(long long voteId);

    MeetingMinutes saveMinutes(long long meetingId,
                               long long editorId,
                               const std::string &summary,
                               const std::string &conclusion);
    MeetingMinutes getMinutes(long long meetingId) const;

    MeetingTodo createTodo(long long meetingId,
                           const std::string &title,
                           long long assigneeId,
                           const std::string &assigneeName,
                           const std::string &deadline);
    std::vector<MeetingTodo> listTodos(long long meetingId) const;
    OperationLog addOperationLog(long long userId,
                                    const std::string &action,
                                    const std::string &targetType,
                                    long long targetId,
                                    const std::string &detail);
    std::vector<OperationLog> listOperationLogs() const;

    bool updateTodo(long long todoId,
                    const std::string &title,
                    long long assigneeId,
                    const std::string &assigneeName,
                    const std::string &deadline,
                    int status);

private:
    std::string generateMeetingNo();

private:
    mutable std::mutex m_mutex;
    long long m_nextUserId;
    long long m_nextMeetingId;
    long long m_nextMessageId;
    long long m_nextFileId;
    long long m_nextVoteId;
    long long m_nextVoteOptionId;
    long long m_nextMinutesId;
    long long m_nextTodoId;
    long long m_nextLogId;
    std::map<long long, User> m_users;
    std::map<std::string, long long> m_userByName;
    std::map<long long, Meeting> m_meetings;
    std::map<std::string, long long> m_meetingByNo;
    std::map<std::string, MeetingMember> m_members;
    std::map<std::string, WaitingRoomEntry> m_waitingRoom;
    std::vector<ChatMessage> m_messages;
    std::map<long long, MeetingFileRecord> m_files;
    std::map<long long, Vote> m_votes;
    std::map<long long, MeetingMinutes> m_minutesByMeeting;
    std::map<long long, MeetingTodo> m_todos;
    std::vector<OperationLog> m_operationLogs;
};

#endif
