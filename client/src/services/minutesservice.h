#ifndef MINUTESSERVICE_H
#define MINUTESSERVICE_H

#include <QObject>
#include "apitypes.h"

class ApiHttpClient;

class MinutesService : public QObject
{
    Q_OBJECT

public:
    explicit MinutesService(ApiHttpClient *client, QObject *parent = 0);

    void getMinutes(qint64 meetingId);
    void saveMinutes(qint64 meetingId, const QString &summary, const QString &conclusion);
    void createTodo(qint64 meetingId, const QString &title, qint64 assigneeId, const QDateTime &deadline);
    void listTodos(qint64 meetingId);
    void updateTodo(qint64 todoId, const QJsonObject &body);

signals:
    void rawJsonLoaded(const ApiError &error, const QJsonObject &data);
    void operationFinished(const ApiError &error);

private:
    ApiHttpClient *m_client;
};

#endif
