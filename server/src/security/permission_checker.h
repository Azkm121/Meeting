#ifndef PERMISSION_CHECKER_H
#define PERMISSION_CHECKER_H

#include <string>
#include "types.h"

class PermissionChecker
{
public:
    bool canHostControl(const MeetingMember &member) const;
    bool canEndMeeting(const MeetingMember &member) const;
};

#endif
