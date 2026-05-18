#ifndef MEETINGSERVICE_H
#define MEETINGSERVICE_H

#include <QObject>
#include "apitypes.h"

class ApiHttpClient;

class MeetingService : public QObject
{
    Q_OBJECT

public:
    explicit MeetingService(ApiHttpClient *client, QObject *parent = 0);

    void createMeeting(const QString &title,
                       const QString &password,
                       bool waitingRoomEnabled,
                       const QDateTime &scheduledStartTime = QDateTime());
    void joinMeeting(const QString &meetingNo,
                     const QString &password,
                     bool audioEnabled,
                     bool videoEnabled);
    void listMeetingHistory(int page = 1, int pageSize = 20, int status = -1);
    void getMeetingDetail(qint64 meetingId);
    void leaveMeeting(qint64 meetingId);
    void endMeeting(qint64 meetingId);
    void setMeetingLock(qint64 meetingId, bool locked);

signals:
    void meetingCreated(const ApiError &error, const MeetingDetail &meeting);
    void meetingJoined(const ApiError &error, const JoinMeetingResult &result);
    void historyLoaded(const ApiError &error, const QList<MeetingSummary> &meetings);
    void detailLoaded(const ApiError &error, const MeetingDetail &meeting);
    void operationFinished(const ApiError &error);

private:
    QString meetingPath(qint64 meetingId, const QString &suffix = QString()) const;

private:
    ApiHttpClient *m_client;
};

#endif
