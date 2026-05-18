#ifndef SERIALIZERS_H
#define SERIALIZERS_H

#include <string>
#include <vector>
#include "types.h"

std::string userToJson(const User &user);
std::string meetingSummaryToJson(const Meeting &meeting, int memberCount);
std::string memberToJson(const MeetingMember &member);
std::string meetingDetailToJson(const Meeting &meeting,
                                const std::vector<MeetingMember> &members);
std::string chatMessageToJson(const ChatMessage &message);
std::string meetingFileToJson(const MeetingFileRecord &file);
std::string voteToJson(const Vote &vote);
std::string voteResultToJson(const Vote &vote);
std::string minutesToJson(const MeetingMinutes &minutes);
std::string todoToJson(const MeetingTodo &todo);
std::string waitingRoomEntryToJson(const WaitingRoomEntry &entry);
std::string operationLogToJson(const OperationLog &log);

#endif
