#ifndef MEMBERSERVICE_H
#define MEMBERSERVICE_H

#include <QObject>
#include "apitypes.h"

class ApiHttpClient;

class MemberService : public QObject
{
    Q_OBJECT

public:
    explicit MemberService(ApiHttpClient *client, QObject *parent = 0);

    void listMembers(qint64 meetingId);
    void muteMember(qint64 meetingId, qint64 userId, bool audioMuted, bool videoMuted);
    void muteAll(qint64 meetingId, bool audioMuted, bool allowSelfUnmute);
    void kickMember(qint64 meetingId, qint64 userId);
    void transferHost(qint64 meetingId, qint64 targetUserId);
    void listWaitingRoom(qint64 meetingId);
    void approveWaitingMember(qint64 meetingId, qint64 userId, bool approved, const QString &reason);

signals:
    void membersLoaded(const ApiError &error, const QList<MeetingMember> &members);
    void waitingRoomLoaded(const ApiError &error, const QList<MeetingMember> &members);
    void operationFinished(const ApiError &error);

private:
    ApiHttpClient *m_client;
};

#endif
