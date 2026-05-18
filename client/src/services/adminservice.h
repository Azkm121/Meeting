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

    void listOnlineUsers();
    void listActiveMeetings();
    void getSystemStatus();
    void listOperationLogs();

signals:
    void rawJsonLoaded(const ApiError &error, const QJsonObject &data);

private:
    ApiHttpClient *m_client;
};

#endif
