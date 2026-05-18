#include "signalingclient.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>

SignalingClient::SignalingClient(QObject *parent)
    : QObject(parent),
      m_seq(0)
{
    connect(&m_socket, SIGNAL(connected()), this, SLOT(onConnected()));
    connect(&m_socket, SIGNAL(disconnected()), this, SLOT(onDisconnected()));
    connect(&m_socket, SIGNAL(readyRead()), this, SLOT(onReadyRead()));
    connect(&m_socket, SIGNAL(error(QAbstractSocket::SocketError)), this, SLOT(onDisconnected()));

    m_heartbeatTimer.setInterval(15000);
    connect(&m_heartbeatTimer, SIGNAL(timeout()), this, SLOT(sendHeartbeat()));
}

void SignalingClient::connectToServer(const ServerEndpoint &endpoint, const QString &token)
{
    m_token = token;
    m_socket.abort();
    m_socket.connectToHost(endpoint.host, endpoint.port);
}

void SignalingClient::disconnectFromServer()
{
    m_heartbeatTimer.stop();
    m_socket.disconnectFromHost();
}

void SignalingClient::joinMeeting(qint64 meetingId)
{
    QJsonObject body;
    body.insert("meeting_id", static_cast<double>(meetingId));
    sendEvent("JOIN_SIGNALING_REQ", body);
}

void SignalingClient::leaveMeeting(qint64 meetingId)
{
    QJsonObject body;
    body.insert("meeting_id", static_cast<double>(meetingId));
    sendEvent("LEAVE_SIGNALING_REQ", body);
}

void SignalingClient::sendMediaState(qint64 meetingId, bool audioMuted, bool videoMuted)
{
    QJsonObject body;
    body.insert("meeting_id", static_cast<double>(meetingId));
    body.insert("audio_muted", audioMuted);
    body.insert("video_muted", videoMuted);
    sendEvent("MEDIA_STATE_CHANGE_REQ", body);
}

void SignalingClient::sendScreenShareState(qint64 meetingId, bool sharing)
{
    QJsonObject body;
    body.insert("meeting_id", static_cast<double>(meetingId));
    body.insert("sharing_screen", sharing);
    sendEvent("SCREEN_SHARE_STATE_REQ", body);
}

bool SignalingClient::isConnected() const
{
    return m_socket.state() == QAbstractSocket::ConnectedState;
}

void SignalingClient::onConnected()
{
    m_heartbeatTimer.start();
    emit connected();
}

void SignalingClient::onDisconnected()
{
    m_heartbeatTimer.stop();
    if (m_socket.error() != QAbstractSocket::UnknownSocketError) {
        emit errorOccurred(m_socket.errorString());
    }
    emit disconnected();
}

void SignalingClient::onReadyRead()
{
    m_buffer.append(m_socket.readAll());

    int newlineIndex = m_buffer.indexOf('\n');
    while (newlineIndex >= 0) {
        const QByteArray line = m_buffer.left(newlineIndex).trimmed();
        m_buffer.remove(0, newlineIndex + 1);

        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(line, &parseError);
        if (parseError.error == QJsonParseError::NoError && document.isObject()) {
            const QJsonObject root = document.object();
            emit eventReceived(root.value("type").toString(),
                               root.value("body").toObject());
        }

        newlineIndex = m_buffer.indexOf('\n');
    }
}

void SignalingClient::sendHeartbeat()
{
    sendEvent("HEARTBEAT", QJsonObject());
}

void SignalingClient::sendEvent(const QString &type, const QJsonObject &body)
{
    if (!isConnected()) {
        return;
    }

    QJsonObject root;
    root.insert("type", type);
    root.insert("seq", nextSeq());
    root.insert("token", m_token);
    root.insert("timestamp", static_cast<int>(QDateTime::currentDateTimeUtc().toTime_t()));
    root.insert("body", body);

    QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Compact);
    bytes.append('\n');
    m_socket.write(bytes);
}

QString SignalingClient::nextSeq()
{
    ++m_seq;
    return QString::number(m_seq);
}
