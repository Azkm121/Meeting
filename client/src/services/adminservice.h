#ifndef ADMINSERVICE_H
#define ADMINSERVICE_H

#include <QObject>
#include "apitypes.h"

class ApiHttpClient;

class AdminService : public QObject
{
    Q_OBJECT

public:
    explicit AdminService(ApiHttpClient *client, QObject *parent = 0);

    void listUsers();
    void listOnlineUsers();
    void listActiveMeetings();
    void getSystemStatus();
    void listOperationLogs();
    void blacklistUser(qint64 userId);
    void unblacklistUser(qint64 userId);
    void disableUser(qint64 userId);
    void enableUser(qint64 userId);
    void kickUser(qint64 userId);

signals:
    void rawJsonLoaded(const ApiError &error, const QJsonObject &data);

private:
    ApiHttpClient *m_client;
};

#endif
