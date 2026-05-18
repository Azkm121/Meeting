#ifndef CLIENTMONITORSERVICE_H
#define CLIENTMONITORSERVICE_H

#include <QObject>
#include "apitypes.h"

class ApiHttpClient;

class ClientMonitorService : public QObject
{
    Q_OBJECT

public:
    explicit ClientMonitorService(ApiHttpClient *client, QObject *parent = 0);

    void sendHeartbeat(qint64 currentMeetingId);
    void reportNetworkQuality(qint64 meetingId,
                              int rttMs,
                              double packetLossRate,
                              int jitterMs,
                              int uplinkKbps,
                              int downlinkKbps,
                              const QString &suggestedVideoLevel);

signals:
    void operationFinished(const ApiError &error);

private:
    ApiHttpClient *m_client;
};

#endif
