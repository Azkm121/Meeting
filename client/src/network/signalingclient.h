#ifndef SIGNALINGCLIENT_H
#define SIGNALINGCLIENT_H

#include <QObject>
#include <QTcpSocket>
#include <QTimer>
#include "apitypes.h"

class SignalingClient : public QObject
{
    Q_OBJECT

public:
    explicit SignalingClient(QObject *parent = 0);

    void connectToServer(const ServerEndpoint &endpoint, const QString &token);
    void disconnectFromServer();
    void joinMeeting(qint64 meetingId);
    void leaveMeeting(qint64 meetingId);
    void sendMediaState(qint64 meetingId, bool audioMuted, bool videoMuted);
    void sendScreenShareState(qint64 meetingId, bool sharing);
    bool isConnected() const;

signals:
    void connected();
    void disconnected();
    void errorOccurred(const QString &message);
    void eventReceived(const QString &type, const QJsonObject &body);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void sendHeartbeat();
    void checkHeartbeatTimeout();

private:
    void sendEvent(const QString &type, const QJsonObject &body);
    QString nextSeq();

private:
    QTcpSocket m_socket;
    QTimer m_heartbeatTimer;
    QTimer m_heartbeatTimeoutTimer;
    QByteArray m_buffer;
    QString m_token;
    qint64 m_lastHeartbeatAckMSecs;
    int m_seq;
    bool m_disconnectedNotified;
};

#endif
