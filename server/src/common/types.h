#ifndef TYPES_H
#define TYPES_H

#include <ctime>
#include <string>
#include <vector>

struct User
{
    long long id;
    std::string username;
    std::string passwordHash;
    std::string nickname;
    std::string email;
    std::string phone;
    int status;
};

struct Meeting
{
    long long id;
    std::string meetingNo;
    std::string title;
    long long creatorId;
    long long hostId;
    int status;
    bool locked;
    bool waitingRoomEnabled;
    std::string passwordHash;
    std::string scheduledStartTime;
    std::time_t createdAt;
};

struct MeetingMember
{
    long long meetingId;
    long long userId;
    std::string nickname;
    std::string role;
    std::string status;
    bool audioMuted;
    bool videoMuted;
    bool sharingScreen;
};

struct ChatMessage
{
    long long id;
    long long meetingId;
    long long senderId;
    std::string senderName;
    std::string content;
    bool pinned;
    std::time_t createdAt;
};

struct MeetingFileRecord
{
    long long id;
    long long meetingId;
    long long uploaderId;
    std::string uploaderName;
    std::string fileName;
    long long fileSize;
    std::string fileType;
    std::string md5;
    std::string storagePath;
    std::time_t createdAt;
};

struct VoteOption
{
    long long id;
    std::string text;
};

struct VoteRecord
{
    long long userId;
    std::vector<long long> optionIds;
};

struct Vote
{
    long long id;
    long long meetingId;
    long long creatorId;
    std::string title;
    bool multiple;
    bool anonymous;
    bool open;
    std::vector<VoteOption> options;
    std::vector<VoteRecord> records;
    std::time_t createdAt;
};

struct MeetingMinutes
{
    long long id;
    long long meetingId;
    long long editorId;
    std::string summary;
    std::string conclusion;
    std::time_t updatedAt;
};

struct MeetingTodo
{
    long long id;
    long long meetingId;
    std::string title;
    long long assigneeId;
    std::string assigneeName;
    std::string deadline;
    int status;
    std::time_t createdAt;
};


struct OperationLog
{
    long long id;
    long long userId;
    std::string action;
    std::string targetType;
    long long targetId;
    std::string detail;
    std::time_t createdAt;
};
struct WaitingRoomEntry
{
    long long meetingId;
    long long userId;
    std::string nickname;
    std::string status;
    std::time_t createdAt;
};

#endif
