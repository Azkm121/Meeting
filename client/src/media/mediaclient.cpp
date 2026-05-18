#include "mediaclient.h"

#include <QAudioDeviceInfo>
#include <QAudioFormat>
#include <QAudioInput>
#include <QAudioOutput>
#include <QByteArray>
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

QAudioFormat defaultPcmFormat()
{
    QAudioFormat format;
    format.setSampleRate(16000);
    format.setChannelCount(1);
    format.setSampleSize(16);
    format.setCodec("audio/pcm");
    format.setByteOrder(QAudioFormat::LittleEndian);
    format.setSampleType(QAudioFormat::SignedInt);
    return format;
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
      m_audioFormat(defaultPcmFormat()),
      m_audioInput(0),
      m_audioDevice(0),
      m_audioOutput(0),
      m_audioOutputDevice(0),
      m_udpSocket(new QUdpSocket(this)),
      m_keepAliveTimer(new QTimer(this)),
      m_audioSequence(0)
{
    m_keepAliveTimer->setInterval(3000);
    connect(m_keepAliveTimer, SIGNAL(timeout()), this, SLOT(sendKeepAlive()));
    connect(m_udpSocket, SIGNAL(readyRead()), this, SLOT(readPendingDatagrams()));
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

    if (m_udpSocket->state() != QAbstractSocket::BoundState) {
        m_udpSocket->bind(QHostAddress::AnyIPv4, 0, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint);
    }

    m_connected = !m_mediaAddress.isNull() && endpoint.port > 0 && m_udpSocket->state() == QAbstractSocket::BoundState;
    emit connectedChanged(m_connected);
    emit statusMessage(m_connected
                           ? zh("e5aa92e4bd93e9809ae98193e5b7b2e5b0b1e7bbaaefbc9a25313a2532").arg(endpoint.host).arg(endpoint.port)
                           : zh("e5aa92e4bd93e69c8de58aa1e599a8e59cb0e59d80e697a0e69588"));

    if (m_connected) {
        m_keepAliveTimer->start();
        startAudioOutput();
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
    stopAudioOutput();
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
        startAudioOutput();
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

    QAudioDeviceInfo deviceInfo = QAudioDeviceInfo::defaultInputDevice();
    if (deviceInfo.isNull()) {
        emit statusMessage(zh("e69caae58f91e78eb0e9baa6e5858be9a38ee8aebee5a487"));
        m_audioEnabled = false;
        return;
    }
    if (!deviceInfo.isFormatSupported(m_audioFormat)) {
        m_audioFormat = deviceInfo.nearestFormat(m_audioFormat);
    }

    m_audioInput = new QAudioInput(deviceInfo, m_audioFormat, this);
    m_audioInput->setBufferSize(4096);
    m_audioDevice = m_audioInput->start();
    if (!m_audioDevice) {
        m_audioInput->deleteLater();
        m_audioInput = 0;
        emit statusMessage(zh("e9baa6e5858be9a38ee68993e5bc80e5a4b1e8b4a5"));
        return;
    }
    connect(m_audioDevice, SIGNAL(readyRead()), this, SLOT(onAudioInputReady()));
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

void MediaClient::startAudioOutput()
{
    if (!m_connected || m_audioOutput) {
        return;
    }

    QAudioDeviceInfo deviceInfo = QAudioDeviceInfo::defaultOutputDevice();
    if (deviceInfo.isNull()) {
        emit statusMessage(zh("e69caae58f91e78eb0e689ace5a3b0e599a8e8aebee5a487"));
        return;
    }
    QAudioFormat outputFormat = m_audioFormat;
    if (!deviceInfo.isFormatSupported(outputFormat)) {
        outputFormat = deviceInfo.nearestFormat(outputFormat);
    }
    m_audioOutput = new QAudioOutput(deviceInfo, outputFormat, this);
    m_audioOutput->setBufferSize(8192);
    m_audioOutputDevice = m_audioOutput->start();
    if (!m_audioOutputDevice) {
        m_audioOutput->deleteLater();
        m_audioOutput = 0;
        emit statusMessage(zh("e8bf9ce7a88be99fb3e9a291e692ade694bee5a4b1e8b4a5"));
        return;
    }
    emit statusMessage(zh("e8bf9ce7a88be99fb3e9a291e692ade694bee5b7b2e5b0b1e7bbaa"));
}

void MediaClient::stopAudioOutput()
{
    if (!m_audioOutput) {
        return;
    }
    m_audioOutput->stop();
    m_audioOutput->deleteLater();
    m_audioOutput = 0;
    m_audioOutputDevice = 0;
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

void MediaClient::sendAudioPacket(const QByteArray &pcm)
{
    if (!m_connected || !m_audioEnabled || pcm.isEmpty() || m_mediaAddress.isNull()) {
        return;
    }

    QJsonObject packet;
    packet.insert("type", QStringLiteral("audio_frame"));
    packet.insert("meeting_id", QString::number(m_meetingId));
    packet.insert("user_id", QString::number(m_userId));
    packet.insert("seq", static_cast<int>(++m_audioSequence));
    packet.insert("codec", QStringLiteral("pcm_s16le"));
    packet.insert("sample_rate", m_audioFormat.sampleRate());
    packet.insert("channels", m_audioFormat.channelCount());
    packet.insert("payload", QString::fromLatin1(pcm.toBase64()));

    const QByteArray bytes = QJsonDocument(packet).toJson(QJsonDocument::Compact);
    m_udpSocket->writeDatagram(bytes, m_mediaAddress, static_cast<quint16>(m_endpoint.port));
}

void MediaClient::sendKeepAlive()
{
    sendMediaStatePacket();
}

void MediaClient::onAudioInputReady()
{
    if (!m_audioDevice) {
        return;
    }
    const int maxPayloadBytes = 640;
    while (m_audioDevice->bytesAvailable() >= maxPayloadBytes) {
        sendAudioPacket(m_audioDevice->read(maxPayloadBytes));
    }
}

void MediaClient::readPendingDatagrams()
{
    while (m_udpSocket->hasPendingDatagrams()) {
        QByteArray datagram;
        datagram.resize(static_cast<int>(m_udpSocket->pendingDatagramSize()));
        QHostAddress sender;
        quint16 senderPort = 0;
        m_udpSocket->readDatagram(datagram.data(), datagram.size(), &sender, &senderPort);

        QJsonParseError parseError;
        const QJsonDocument doc = QJsonDocument::fromJson(datagram, &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
            continue;
        }
        const QJsonObject packet = doc.object();
        if (packet.value("type").toString() != QStringLiteral("audio_frame")) {
            continue;
        }
        if (packet.value("meeting_id").toString().toLongLong() != m_meetingId) {
            continue;
        }
        if (packet.value("user_id").toString().toLongLong() == m_userId) {
            continue;
        }
        if (!m_audioOutputDevice) {
            startAudioOutput();
        }
        if (!m_audioOutputDevice) {
            continue;
        }
        const QByteArray pcm = QByteArray::fromBase64(packet.value("payload").toString().toLatin1());
        if (!pcm.isEmpty()) {
            m_audioOutputDevice->write(pcm);
        }
    }
}
