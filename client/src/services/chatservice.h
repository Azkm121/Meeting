#ifndef CHATSERVICE_H
#define CHATSERVICE_H

#include <QObject>
#include "apitypes.h"

class ApiHttpClient;

class ChatService : public QObject
{
    Q_OBJECT

public:
    explicit ChatService(ApiHttpClient *client, QObject *parent = 0);

    void listMessages(qint64 meetingId, int page = 1, int pageSize = 50);
    void sendTextMessage(qint64 meetingId, const QString &content);
    void pinMessage(qint64 meetingId, qint64 messageId, bool pinned);

signals:
    void messagesLoaded(const ApiError &error, const QList<ChatMessage> &messages);
    void messageSent(const ApiError &error, const ChatMessage &message);
    void operationFinished(const ApiError &error);

private:
    ApiHttpClient *m_client;
};

#endif
