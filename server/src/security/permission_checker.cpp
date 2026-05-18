#include "permission_checker.h"

bool PermissionChecker::canHostControl(const MeetingMember &member) const
{
    return member.role == "host" || member.role == "co_host" || member.role == "admin";
}

bool PermissionChecker::canEndMeeting(const MeetingMember &member) const
{
    return member.role == "host" || member.role == "admin";
}
