#include "signalingclient.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>

namespace {
const int kMaxSignalingBufferBytes = 64 * 1024;
const int kHeartbeatIntervalMSecs = 15000;
const int kHeartbeatTimeoutMSecs = 45000;
}

SignalingClient::SignalingClient(QObject *parent)
    : QObject(parent),
      m_lastHeartbeatAckMSecs(0),
      m_seq(0),
      m_disconnectedNotified(false)
{
    connect(&m_socket, SIGNAL(connected()), this, SLOT(onConnected()));
    connect(&m_socket, SIGNAL(disconnected()), this, SLOT(onDisconnected()));
    connect(&m_socket, SIGNAL(readyRead()), this, SLOT(onReadyRead()));
    connect(&m_socket, SIGNAL(error(QAbstractSocket::SocketError)), this, SLOT(onDisconnected()));

    m_heartbeatTimer.setInterval(kHeartbeatIntervalMSecs);
    connect(&m_heartbeatTimer, SIGNAL(timeout()), this, SLOT(sendHeartbeat()));

    m_heartbeatTimeoutTimer.setInterval(kHeartbeatIntervalMSecs);
    connect(&m_heartbeatTimeoutTimer, SIGNAL(timeout()), this, SLOT(checkHeartbeatTimeout()));
}

void SignalingClient::connectToServer(const ServerEndpoint &endpoint, const QString &token)
{
    m_token = token;
    m_buffer.clear();
    m_disconnectedNotified = false;
    m_socket.abort();
    m_socket.connectToHost(endpoint.host, endpoint.port);
}

void SignalingClient::disconnectFromServer()
{
    m_heartbeatTimer.stop();
    m_heartbeatTimeoutTimer.stop();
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
    m_disconnectedNotified = false;
    m_lastHeartbeatAckMSecs = QDateTime::currentMSecsSinceEpoch();
    m_heartbeatTimer.start();
    m_heartbeatTimeoutTimer.start();
    emit connected();
}

void SignalingClient::onDisconnected()
{
    m_heartbeatTimer.stop();
    m_heartbeatTimeoutTimer.stop();
    m_buffer.clear();
    if (m_disconnectedNotified) {
        return;
    }
    m_disconnectedNotified = true;
    if (m_socket.error() != QAbstractSocket::UnknownSocketError) {
        emit errorOccurred(m_socket.errorString());
    }
    emit disconnected();
}

void SignalingClient::onReadyRead()
{
    m_buffer.append(m_socket.readAll());
    if (m_buffer.size() > kMaxSignalingBufferBytes) {
        m_heartbeatTimer.stop();
        m_heartbeatTimeoutTimer.stop();
        m_disconnectedNotified = true;
        emit errorOccurred(QStringLiteral("信令消息过大，已断开连接"));
        m_socket.abort();
        emit disconnected();
        return;
    }

    int newlineIndex = m_buffer.indexOf('\n');
    while (newlineIndex >= 0) {
        const QByteArray line = m_buffer.left(newlineIndex).trimmed();
        m_buffer.remove(0, newlineIndex + 1);

        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(line, &parseError);
        if (parseError.error == QJsonParseError::NoError && document.isObject()) {
            const QJsonObject root = document.object();
            const QString type = root.value("type").toString();
            if (type == QStringLiteral("HEARTBEAT_ACK")) {
                m_lastHeartbeatAckMSecs = QDateTime::currentMSecsSinceEpoch();
            }
            emit eventReceived(type, root.value("body").toObject());
        }

        newlineIndex = m_buffer.indexOf('\n');
    }
}

void SignalingClient::sendHeartbeat()
{
    sendEvent("HEARTBEAT", QJsonObject());
}

void SignalingClient::checkHeartbeatTimeout()
{
    if (!isConnected()) {
        return;
    }

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (m_lastHeartbeatAckMSecs > 0 && now - m_lastHeartbeatAckMSecs > kHeartbeatTimeoutMSecs) {
        m_heartbeatTimer.stop();
        m_heartbeatTimeoutTimer.stop();
        m_disconnectedNotified = true;
        emit errorOccurred(QStringLiteral("信令心跳超时，已断开连接"));
        m_socket.abort();
        emit disconnected();
    }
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
