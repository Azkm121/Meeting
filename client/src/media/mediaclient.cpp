#include "mediaclient.h"

#include <QByteArray>

#include <QAudioDeviceInfo>
#include <QAudioFormat>
#include <QAudioInput>
#include <QCamera>
#include <QCameraInfo>
#include <QCameraViewfinder>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>
#include <QUdpSocket>

namespace {
QString zh(const char *hex)
{
    return QString::fromUtf8(QByteArray::fromHex(hex));
}
}

MediaClient::MediaClient(QObject *parent)
    : QObject(parent),
      m_meetingId(0),
      m_userId(0),
      m_connected(false),
      m_audioEnabled(true),
      m_videoEnabled(false),
      m_viewfinder(0),
      m_camera(0),
      m_audioInput(0),
      m_audioDevice(0),
      m_udpSocket(new QUdpSocket(this)),
      m_keepAliveTimer(new QTimer(this))
{
    m_keepAliveTimer->setInterval(3000);
    connect(m_keepAliveTimer, SIGNAL(timeout()), this, SLOT(sendKeepAlive()));
}

void MediaClient::connectToMediaServer(const MediaServerEndpoint &endpoint, qint64 meetingId, qint64 userId)
{
    m_endpoint = endpoint;
    m_meetingId = meetingId;
    m_userId = userId;
    m_mediaAddress = QHostAddress(endpoint.host);
    if (m_mediaAddress.isNull() && endpoint.host == QStringLiteral("localhost")) {
        m_mediaAddress = QHostAddress::LocalHost;
    }

    m_connected = !m_mediaAddress.isNull() && endpoint.port > 0;
    emit connectedChanged(m_connected);
    emit statusMessage(m_connected
                           ? zh("e5aa92e4bd93e9809ae98193e5b7b2e5b0b1e7bbaaefbc9a25313a2532").arg(endpoint.host).arg(endpoint.port)
                           : zh("e5aa92e4bd93e69c8de58aa1e599a8e59cb0e59d80e697a0e69588"));

    if (m_connected) {
        m_keepAliveTimer->start();
        sendMediaStatePacket();
        if (m_audioEnabled) {
            startAudioInput();
        }
        if (m_videoEnabled) {
            startCamera();
        }
    }
}

void MediaClient::disconnectFromMediaServer()
{
    stopCamera();
    stopAudioInput();
    m_keepAliveTimer->stop();

    if (!m_connected) {
        return;
    }
    m_connected = false;
    emit connectedChanged(false);
    emit statusMessage(zh("e5aa92e4bd93e9809ae98193e5b7b2e696ade5bc80"));
}

void MediaClient::setAudioEnabled(bool enabled)
{
    if (m_audioEnabled == enabled) {
        return;
    }
    m_audioEnabled = enabled;
    if (enabled) {
        startAudioInput();
    } else {
        stopAudioInput();
    }
    sendMediaStatePacket();
    emit localMediaStateChanged(m_audioEnabled, m_videoEnabled);
}

void MediaClient::setVideoEnabled(bool enabled)
{
    if (m_videoEnabled == enabled) {
        return;
    }
    m_videoEnabled = enabled;
    if (enabled) {
        startCamera();
    } else {
        stopCamera();
    }
    sendMediaStatePacket();
    emit localMediaStateChanged(m_audioEnabled, m_videoEnabled);
}

void MediaClient::setVideoViewfinder(QCameraViewfinder *viewfinder)
{
    m_viewfinder = viewfinder;
    if (m_camera && m_viewfinder) {
        m_camera->setViewfinder(m_viewfinder);
    }
}

bool MediaClient::audioEnabled() const
{
    return m_audioEnabled;
}

bool MediaClient::videoEnabled() const
{
    return m_videoEnabled;
}

bool MediaClient::connected() const
{
    return m_connected;
}

void MediaClient::startAudioInput()
{
    if (!m_connected || m_audioInput) {
        return;
    }

    QAudioFormat format;
    format.setSampleRate(16000);
    format.setChannelCount(1);
    format.setSampleSize(16);
    format.setCodec("audio/pcm");
    format.setByteOrder(QAudioFormat::LittleEndian);
    format.setSampleType(QAudioFormat::SignedInt);

    QAudioDeviceInfo deviceInfo = QAudioDeviceInfo::defaultInputDevice();
    if (deviceInfo.isNull()) {
        emit statusMessage(zh("e69caae58f91e78eb0e9baa6e5858be9a38ee8aebee5a487"));
        m_audioEnabled = false;
        return;
    }
    if (!deviceInfo.isFormatSupported(format)) {
        format = deviceInfo.nearestFormat(format);
    }

    m_audioInput = new QAudioInput(deviceInfo, format, this);
    m_audioDevice = m_audioInput->start();
    emit statusMessage(zh("e9baa6e5858be9a38ee5b7b2e68993e5bc80"));
}

void MediaClient::stopAudioInput()
{
    if (!m_audioInput) {
        return;
    }
    m_audioInput->stop();
    m_audioInput->deleteLater();
    m_audioInput = 0;
    m_audioDevice = 0;
    emit statusMessage(zh("e9baa6e5858be9a38ee5b7b2e585b3e997ad"));
}

void MediaClient::startCamera()
{
    if (!m_connected || m_camera) {
        return;
    }
    if (!m_viewfinder) {
        emit statusMessage(zh("e8a786e9a291e9a284e8a788e68ea7e4bbb6e69caae5b0b1e7bbaa"));
        m_videoEnabled = false;
        return;
    }

    const QList<QCameraInfo> cameras = QCameraInfo::availableCameras();
    if (cameras.isEmpty()) {
        emit statusMessage(zh("e69caae58f91e78eb0e69184e5838fe5a4b4e8aebee5a487"));
        m_videoEnabled = false;
        return;
    }

    m_camera = new QCamera(cameras.first(), this);
    m_camera->setViewfinder(m_viewfinder);
    m_camera->start();
    emit statusMessage(zh("e69184e5838fe5a4b4e5b7b2e68993e5bc80"));
}

void MediaClient::stopCamera()
{
    if (!m_camera) {
        return;
    }
    m_camera->stop();
    m_camera->deleteLater();
    m_camera = 0;
    emit statusMessage(zh("e69184e5838fe5a4b4e5b7b2e585b3e997ad"));
}

void MediaClient::sendMediaStatePacket()
{
    if (!m_connected || m_endpoint.port <= 0 || m_mediaAddress.isNull()) {
        return;
    }

    QJsonObject packet;
    packet.insert("type", QStringLiteral("media_state"));
    packet.insert("meeting_id", QString::number(m_meetingId));
    packet.insert("user_id", QString::number(m_userId));
    packet.insert("audio_enabled", m_audioEnabled);
    packet.insert("video_enabled", m_videoEnabled);
    packet.insert("room_token", m_endpoint.roomToken);

    const QByteArray bytes = QJsonDocument(packet).toJson(QJsonDocument::Compact);
    m_udpSocket->writeDatagram(bytes, m_mediaAddress, static_cast<quint16>(m_endpoint.port));
}

void MediaClient::sendKeepAlive()
{
    sendMediaStatePacket();
}


