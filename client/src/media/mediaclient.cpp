#include "mediaclient.h"

#ifdef USE_FFMPEG
#include "ffmpegcodec.h"
#endif

#include <QAudioDeviceInfo>
#include <QAudioFormat>
#include <QAudioInput>
#include <QAudioOutput>
#include <QBuffer>
#include <QByteArray>
#include <QCamera>
#include <QCameraInfo>
#include <QCameraViewfinder>
#include <QCameraViewfinderSettings>
#include <QColor>
#include <QDateTime>
#include <QImage>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QPixmap>
#include <QSize>
#include <QtGlobal>
#include <QScreen>
#include <QGuiApplication>
#include <QTimer>
#include <QUdpSocket>
#include <QVideoFrame>
#include <QVideoProbe>

namespace {
const int kVideoWidth = 640;
const int kVideoHeight = 360;
const int kVideoFps = 15;
const int kVideoFrameIntervalMs = 1000 / kVideoFps;
const int kVideoBitrate = 1200000;
const int kJpegQuality = 75;
const int kMediaChunkBytes = 1200;
const int kVideoAssemblyTimeoutMs = 1000;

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

int clampColor(int value)
{
    if (value < 0) {
        return 0;
    }
    if (value > 255) {
        return 255;
    }
    return value;
}

void setYuvPixel(QImage *image, int x, int y, int yValue, int uValue, int vValue)
{
    const int c = yValue - 16;
    const int d = uValue - 128;
    const int e = vValue - 128;
    const int r = clampColor((298 * c + 409 * e + 128) >> 8);
    const int g = clampColor((298 * c - 100 * d - 208 * e + 128) >> 8);
    const int b = clampColor((298 * c + 516 * d + 128) >> 8);
    image->setPixel(x, y, qRgb(r, g, b));
}

QImage videoFrameToImage(const QVideoFrame &sourceFrame)
{
    QVideoFrame frame(sourceFrame);
    if (!frame.map(QAbstractVideoBuffer::ReadOnly)) {
        return QImage();
    }

    QImage::Format imageFormat = QVideoFrame::imageFormatFromPixelFormat(frame.pixelFormat());
    QImage image;
    if (imageFormat != QImage::Format_Invalid) {
        image = QImage(frame.bits(), frame.width(), frame.height(), frame.bytesPerLine(), imageFormat).copy();
    } else if (frame.pixelFormat() == QVideoFrame::Format_Jpeg) {
        image.loadFromData(frame.bits(), frame.mappedBytes(), "JPG");
    } else if (frame.pixelFormat() == QVideoFrame::Format_YUYV) {
        image = QImage(frame.width(), frame.height(), QImage::Format_RGB888);
        const uchar *src = frame.bits();
        for (int y = 0; y < frame.height(); ++y) {
            const uchar *line = src + y * frame.bytesPerLine();
            for (int x = 0; x + 1 < frame.width(); x += 2) {
                const int offset = x * 2;
                const int y0 = line[offset];
                const int u = line[offset + 1];
                const int y1 = line[offset + 2];
                const int v = line[offset + 3];
                setYuvPixel(&image, x, y, y0, u, v);
                setYuvPixel(&image, x + 1, y, y1, u, v);
            }
        }
    } else if (frame.pixelFormat() == QVideoFrame::Format_UYVY) {
        image = QImage(frame.width(), frame.height(), QImage::Format_RGB888);
        const uchar *src = frame.bits();
        for (int y = 0; y < frame.height(); ++y) {
            const uchar *line = src + y * frame.bytesPerLine();
            for (int x = 0; x + 1 < frame.width(); x += 2) {
                const int offset = x * 2;
                const int u = line[offset];
                const int y0 = line[offset + 1];
                const int v = line[offset + 2];
                const int y1 = line[offset + 3];
                setYuvPixel(&image, x, y, y0, u, v);
                setYuvPixel(&image, x + 1, y, y1, u, v);
            }
        }
    } else if (frame.pixelFormat() == QVideoFrame::Format_NV12 || frame.pixelFormat() == QVideoFrame::Format_NV21) {
        image = QImage(frame.width(), frame.height(), QImage::Format_RGB888);
        const uchar *yPlane = frame.bits();
        const uchar *uvPlane = yPlane + frame.bytesPerLine() * frame.height();
        const bool nv21 = frame.pixelFormat() == QVideoFrame::Format_NV21;
        for (int y = 0; y < frame.height(); ++y) {
            const uchar *yLine = yPlane + y * frame.bytesPerLine();
            const uchar *uvLine = uvPlane + (y / 2) * frame.bytesPerLine();
            for (int x = 0; x < frame.width(); ++x) {
                const int uvOffset = (x / 2) * 2;
                const int first = uvLine[uvOffset];
                const int second = uvLine[uvOffset + 1];
                const int u = nv21 ? second : first;
                const int v = nv21 ? first : second;
                setYuvPixel(&image, x, y, yLine[x], u, v);
            }
        }
    }
    frame.unmap();
    return image;
}

qint64 jsonInt64(const QJsonValue &value)
{
    if (value.isString()) {
        return value.toString().toLongLong();
    }
    if (value.isDouble()) {
        return static_cast<qint64>(value.toDouble());
    }
    return 0;
}

QCameraViewfinderSettings chooseViewfinderSettings(const QList<QCameraViewfinderSettings> &settingsList)
{
    QCameraViewfinderSettings best;
    int bestScore = 2147483647;
    for (int i = 0; i < settingsList.size(); ++i) {
        const QCameraViewfinderSettings item = settingsList.at(i);
        const QSize size = item.resolution();
        if (size.isEmpty()) {
            continue;
        }
        const qreal fps = item.maximumFrameRate() > 0.1 ? item.maximumFrameRate() : item.minimumFrameRate();
        const int fpsScore = fps > 0.1 ? static_cast<int>(qAbs(fps - kVideoFps) * 100.0) : 1000;
        const int score = qAbs(size.width() - kVideoWidth)
                        + qAbs(size.height() - kVideoHeight)
                        + fpsScore;
        if (score < bestScore) {
            bestScore = score;
            best = item;
        }
    }
    return best;
}
}

MediaClient::MediaClient(QObject *parent)
    : QObject(parent),
      m_meetingId(0),
      m_userId(0),
      m_connected(false),
      m_audioEnabled(true),
      m_videoEnabled(false),
      m_screenShareEnabled(false),
      m_viewfinder(0),
      m_camera(0),
      m_videoProbe(0),
      m_audioFormat(defaultPcmFormat()),
      m_audioInput(0),
      m_audioDevice(0),
      m_audioOutput(0),
      m_audioOutputDevice(0),
      m_udpSocket(new QUdpSocket(this)),
      m_keepAliveTimer(new QTimer(this)),
      m_screenShareTimer(new QTimer(this)),
      m_audioSequence(0),
      m_videoSequence(0),
      m_lastVideoSentMs(0),
      m_lastVideoStatusMs(0),
      m_lastRemoteVideoStatusMs(0)
#ifdef USE_FFMPEG
      ,
      m_videoEncoder(new FFmpegVideoEncoder),
      m_h264Decoder(new FFmpegVideoDecoder),
      m_h265Decoder(new FFmpegVideoDecoder),
      m_opusEncoder(new FFmpegOpusEncoder),
      m_opusDecoder(new FFmpegOpusDecoder),
      m_ffmpegVideoReady(false),
      m_opusReady(false)
#endif
{
    m_keepAliveTimer->setInterval(3000);
    connect(m_keepAliveTimer, SIGNAL(timeout()), this, SLOT(sendKeepAlive()));
    m_screenShareTimer->setInterval(500);
    connect(m_screenShareTimer, SIGNAL(timeout()), this, SLOT(captureAndSendScreen()));
    connect(m_udpSocket, SIGNAL(readyRead()), this, SLOT(readPendingDatagrams()));
#ifdef USE_FFMPEG
    m_ffmpegVideoReady = m_videoEncoder->openH264(kVideoWidth, kVideoHeight, kVideoFps, kVideoBitrate) && m_h264Decoder->openH264();
    if (!m_ffmpegVideoReady) {
        emit statusMessage(zh("46466d706567204832363420e5889de5a78be58c96e5a4b1e8b4a5efbc8ce5b086e4bdbfe794a84a504547"));
    }
    m_opusReady = m_opusEncoder->open(16000, 1, 24000) && m_opusDecoder->open(16000, 1);
    if (!m_opusReady) {
        emit statusMessage(zh("4f70757320e5889de5a78be58c96e5a4b1e8b4a5efbc8ce5b086e4bdbfe794a850434d"));
    }
#endif
}

MediaClient::~MediaClient()
{
    disconnectFromMediaServer();
#ifdef USE_FFMPEG
    delete m_videoEncoder;
    delete m_h264Decoder;
    delete m_h265Decoder;
    delete m_opusEncoder;
    delete m_opusDecoder;
#endif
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
        if (m_audioEnabled) {
            startAudioInput();
        }
        if (m_videoEnabled) {
            startCamera();
        }
        sendMediaStatePacket();
    }
}

void MediaClient::disconnectFromMediaServer()
{
    stopScreenShare();
    stopCamera();
    stopAudioInput();
    stopAudioOutput();
    m_keepAliveTimer->stop();
    m_videoAssemblies.clear();
    m_lastRenderedVideoSeq.clear();
    m_lastPlayedAudioSeq.clear();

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

void MediaClient::setScreenShareEnabled(bool enabled)
{
    if (m_screenShareEnabled == enabled) {
        return;
    }
    m_screenShareEnabled = enabled;
    if (enabled) {
        startScreenShare();
    } else {
        stopScreenShare();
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

bool MediaClient::screenShareEnabled() const
{
    return m_screenShareEnabled;
}

bool MediaClient::connected() const
{
    return m_connected;
}

quint32 MediaClient::makeSsrc(const QString &streamType) const
{
    quint32 hash = 2166136261u;
    const QString source = QStringLiteral("%1:%2:%3").arg(m_meetingId).arg(m_userId).arg(streamType);
    const QByteArray bytes = source.toUtf8();
    for (int i = 0; i < bytes.size(); ++i) {
        hash ^= static_cast<unsigned char>(bytes.at(i));
        hash *= 16777619u;
    }
    return hash == 0 ? 1u : hash;
}

qint64 MediaClient::rtpTimestamp() const
{
    return QDateTime::currentMSecsSinceEpoch();
}

void MediaClient::fillRtpFields(QJsonObject *packet,
                                const QString &streamType,
                                const QString &codec,
                                quint32 sequence,
                                qint64 timestamp,
                                int payloadType) const
{
    if (!packet) {
        return;
    }
    packet->insert("rtp_version", 1);
    packet->insert("ssrc", QString::number(makeSsrc(streamType)));
    packet->insert("rtp_seq", static_cast<int>(sequence));
    packet->insert("rtp_timestamp", QString::number(timestamp));
    packet->insert("payload_type", payloadType);
    packet->insert("stream_type", streamType);
    packet->insert("codec", codec);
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
    QStringList cameraNames;
    for (int i = 0; i < cameras.size(); ++i) {
        cameraNames.append(QStringLiteral("%1=%2").arg(i).arg(cameras.at(i).description()));
    }
    emit statusMessage(QStringLiteral("摄像头列表：%1").arg(cameraNames.join(QStringLiteral("; "))));

    bool cameraIndexOk = false;
    int cameraIndex = qEnvironmentVariableIntValue("MEETING_CAMERA_INDEX", &cameraIndexOk);
    if (!cameraIndexOk || cameraIndex < 0 || cameraIndex >= cameras.size()) {
        cameraIndex = 0;
    }
    emit statusMessage(QStringLiteral("摄像头设备：%1 - %2").arg(cameraIndex).arg(cameras.at(cameraIndex).description()));

    m_camera = new QCamera(cameras.at(cameraIndex), this);
    connect(m_camera, SIGNAL(error(QCamera::Error)), this, SLOT(onCameraError(QCamera::Error)));
    const QCameraViewfinderSettings selectedSettings = chooseViewfinderSettings(m_camera->supportedViewfinderSettings());
    if (!selectedSettings.resolution().isEmpty()) {
        m_camera->setViewfinderSettings(selectedSettings);
        const qreal fps = selectedSettings.maximumFrameRate() > 0.1
                              ? selectedSettings.maximumFrameRate()
                              : selectedSettings.minimumFrameRate();
        emit statusMessage(QStringLiteral("摄像头采集：%1x%2 @ %3fps")
                           .arg(selectedSettings.resolution().width())
                           .arg(selectedSettings.resolution().height())
                           .arg(fps));
    } else {
        emit statusMessage(QStringLiteral("摄像头使用默认采集参数"));
    }
    m_camera->setViewfinder(m_viewfinder);
    m_videoProbe = new QVideoProbe(this);
    if (m_videoProbe->setSource(m_camera)) {
        connect(m_videoProbe, SIGNAL(videoFrameProbed(QVideoFrame)), this, SLOT(onVideoFrameProbed(QVideoFrame)));
    } else {
        emit statusMessage(zh("e8a786e9a291e98787e99b86e68ea2e6b58be5a4b1e8b4a5efbc8ce4bb85e69cace59cb0e9a284e8a788"));
    }
    m_camera->start();
    emit statusMessage(zh("e69184e5838fe5a4b4e5b7b2e68993e5bc80"));
}

void MediaClient::onCameraError(QCamera::Error error)
{
    Q_UNUSED(error);
    emit statusMessage(m_camera
                           ? QStringLiteral("摄像头错误：%1").arg(m_camera->errorString())
                           : QStringLiteral("摄像头打开失败"));
    m_videoEnabled = false;
    sendMediaStatePacket();
    emit localMediaStateChanged(m_audioEnabled, m_videoEnabled);
}

void MediaClient::stopCamera()
{
    if (m_videoProbe) {
        m_videoProbe->deleteLater();
        m_videoProbe = 0;
    }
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
    fillRtpFields(&packet, QStringLiteral("control"), QStringLiteral("json"), 0, rtpTimestamp(), 0);
    packet.insert("audio_enabled", m_audioEnabled);
    packet.insert("video_enabled", m_videoEnabled);
    packet.insert("sharing_screen", m_screenShareEnabled);
    packet.insert("room_token", m_endpoint.roomToken);

    const QByteArray bytes = QJsonDocument(packet).toJson(QJsonDocument::Compact);
    m_udpSocket->writeDatagram(bytes, m_mediaAddress, static_cast<quint16>(m_endpoint.port));
}

void MediaClient::sendAudioPacket(const QByteArray &pcm)
{
    if (!m_connected || !m_audioEnabled || pcm.isEmpty() || m_mediaAddress.isNull()) {
        return;
    }

    QByteArray payload = pcm;
    QString codec = QStringLiteral("pcm_s16le");
#ifdef USE_FFMPEG
    if (m_opusReady) {
        const QByteArray opus = m_opusEncoder->encodePcmS16le(pcm);
        if (!opus.isEmpty()) {
            payload = opus;
            codec = QStringLiteral("opus");
        }
    }
#endif

    QJsonObject packet;
    packet.insert("type", QStringLiteral("audio_frame"));
    packet.insert("meeting_id", QString::number(m_meetingId));
    packet.insert("user_id", QString::number(m_userId));
    const quint32 seq = ++m_audioSequence;
    packet.insert("seq", static_cast<int>(seq));
    fillRtpFields(&packet, QStringLiteral("audio"), codec, seq, rtpTimestamp(), codec == QStringLiteral("opus") ? 111 : 96);
    packet.insert("sample_rate", m_audioFormat.sampleRate());
    packet.insert("channels", m_audioFormat.channelCount());
    packet.insert("payload", QString::fromLatin1(payload.toBase64()));

    const QByteArray bytes = QJsonDocument(packet).toJson(QJsonDocument::Compact);
    m_udpSocket->writeDatagram(bytes, m_mediaAddress, static_cast<quint16>(m_endpoint.port));
}

void MediaClient::sendVideoPacket(const QByteArray &jpeg)
{
    if (!m_connected || !m_videoEnabled || jpeg.isEmpty() || m_mediaAddress.isNull()) {
        return;
    }
    sendImagePacket(jpeg, QStringLiteral("video_frame"), kVideoWidth, kVideoHeight);
}

void MediaClient::sendImagePacket(const QByteArray &jpeg, const QString &type, int width, int height)
{
    if (!m_connected || jpeg.isEmpty() || m_mediaAddress.isNull()) {
        return;
    }
    const int chunkBytes = kMediaChunkBytes;
    const int chunkCount = (jpeg.size() + chunkBytes - 1) / chunkBytes;
    const quint32 frameId = ++m_videoSequence;
    const qint64 frameTimestamp = rtpTimestamp();
    const QString streamType = type == QStringLiteral("screen_frame") ? QStringLiteral("screen") : QStringLiteral("video");
    for (int i = 0; i < chunkCount; ++i) {
        const QByteArray chunk = jpeg.mid(i * chunkBytes, chunkBytes);
        QJsonObject packet;
        packet.insert("type", type);
        packet.insert("meeting_id", QString::number(m_meetingId));
        packet.insert("user_id", QString::number(m_userId));
        packet.insert("seq", static_cast<int>(frameId));
        fillRtpFields(&packet, streamType, QStringLiteral("jpeg"), frameId, frameTimestamp, streamType == QStringLiteral("screen") ? 99 : 98);
        packet.insert("chunk_index", i);
        packet.insert("chunk_count", chunkCount);
        packet.insert("width", width);
        packet.insert("height", height);
        packet.insert("payload", QString::fromLatin1(chunk.toBase64()));
        const QByteArray bytes = QJsonDocument(packet).toJson(QJsonDocument::Compact);
        m_udpSocket->writeDatagram(bytes, m_mediaAddress, static_cast<quint16>(m_endpoint.port));
    }
}

void MediaClient::sendEncodedVideoPacket(const QByteArray &encoded, const QString &codec, int width, int height)
{
    if (!m_connected || !m_videoEnabled || encoded.isEmpty() || m_mediaAddress.isNull()) {
        return;
    }
    const int chunkBytes = kMediaChunkBytes;
    const int chunkCount = (encoded.size() + chunkBytes - 1) / chunkBytes;
    const quint32 frameId = ++m_videoSequence;
    const qint64 frameTimestamp = rtpTimestamp();
    for (int i = 0; i < chunkCount; ++i) {
        const QByteArray chunk = encoded.mid(i * chunkBytes, chunkBytes);
        QJsonObject packet;
        packet.insert("type", QStringLiteral("video_frame"));
        packet.insert("meeting_id", QString::number(m_meetingId));
        packet.insert("user_id", QString::number(m_userId));
        packet.insert("seq", static_cast<int>(frameId));
        fillRtpFields(&packet, QStringLiteral("video"), codec, frameId, frameTimestamp, codec == QStringLiteral("h264") ? 102 : 103);
        packet.insert("chunk_index", i);
        packet.insert("chunk_count", chunkCount);
        packet.insert("width", width);
        packet.insert("height", height);
        packet.insert("payload", QString::fromLatin1(chunk.toBase64()));
        const QByteArray bytes = QJsonDocument(packet).toJson(QJsonDocument::Compact);
        m_udpSocket->writeDatagram(bytes, m_mediaAddress, static_cast<quint16>(m_endpoint.port));
    }
}

void MediaClient::startScreenShare()
{
    if (!m_connected) {
        return;
    }
    if (!m_screenShareTimer->isActive()) {
        m_screenShareTimer->start();
        captureAndSendScreen();
    }
    emit statusMessage(zh("e5b18fe5b995e585b1e4baabe5b7b2e5bc80e590af"));
}

void MediaClient::stopScreenShare()
{
    if (m_screenShareTimer->isActive()) {
        m_screenShareTimer->stop();
    }
    if (m_screenShareEnabled) {
        emit statusMessage(zh("e5b18fe5b995e585b1e4baabe5b7b2e585b3e997ad"));
    }
}

void MediaClient::captureAndSendScreen()
{
    if (!m_connected || !m_screenShareEnabled) {
        return;
    }
    QScreen *screen = QGuiApplication::primaryScreen();
    if (!screen) {
        emit statusMessage(zh("e69caae58f91e78eb0e58fafe585b1e4baabe79a84e5b18fe5b995"));
        return;
    }
    const QPixmap desktop = screen->grabWindow(0);
    if (desktop.isNull()) {
        return;
    }

    QImage image = desktop.toImage().convertToFormat(QImage::Format_RGB888)
                       .scaled(480, 270, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    QByteArray jpeg;
    QBuffer buffer(&jpeg);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "JPG", 35);
    sendImagePacket(jpeg, QStringLiteral("screen_frame"), image.width(), image.height());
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

void MediaClient::onVideoFrameProbed(const QVideoFrame &frame)
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (now - m_lastVideoSentMs < kVideoFrameIntervalMs) {
        return;
    }
    m_lastVideoSentMs = now;

    QImage image = videoFrameToImage(frame);
    if (image.isNull()) {
        return;
    }
    image = image.convertToFormat(QImage::Format_RGB888)
                .scaled(kVideoWidth, kVideoHeight, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                .mirrored(false, true);
#ifdef USE_FFMPEG
    if (m_ffmpegVideoReady) {
        const QByteArray h264 = m_videoEncoder->encode(image);
        if (!h264.isEmpty()) {
            sendEncodedVideoPacket(h264, QStringLiteral("h264"), image.width(), image.height());
            if (now - m_lastVideoStatusMs > 3000) {
                m_lastVideoStatusMs = now;
                emit statusMessage(zh("48323634e8a786e9a291e5b7b2e58f91e98081efbc9a253120e5ad97e88a82").arg(h264.size()));
            }
            return;
        }
    }
#endif
    QByteArray jpeg;
    QBuffer buffer(&jpeg);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "JPG", kJpegQuality);
    sendVideoPacket(jpeg);
    if (now - m_lastVideoStatusMs > 3000) {
        m_lastVideoStatusMs = now;
        emit statusMessage(zh("e8a786e9a291e5b7b2e58f91e98081e588b0e5aa92e4bd93e69c8de58aa1efbc9a253120e5ad97e88a82").arg(jpeg.size()));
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
        if (jsonInt64(packet.value("meeting_id")) != m_meetingId) {
            continue;
        }
        if (jsonInt64(packet.value("user_id")) == m_userId) {
            continue;
        }

        const QString type = packet.value("type").toString();
        if (type == QStringLiteral("audio_frame")) {
            handleAudioFrame(packet);
        } else if (type == QStringLiteral("video_frame")) {
            handleVideoFrame(packet, false);
        } else if (type == QStringLiteral("screen_frame")) {
            handleVideoFrame(packet, true);
        }
    }
}

void MediaClient::handleAudioFrame(const QJsonObject &packet)
{
    const qint64 senderId = jsonInt64(packet.value("user_id"));
    const quint32 seq = static_cast<quint32>(packet.value("rtp_seq").toInt(packet.value("seq").toInt()));
    if (senderId <= 0 || seq == 0) {
        return;
    }
    if (m_lastPlayedAudioSeq.contains(senderId) && seq <= m_lastPlayedAudioSeq.value(senderId)) {
        return;
    }

    if (!m_audioOutputDevice) {
        startAudioOutput();
    }
    if (!m_audioOutputDevice) {
        return;
    }
    QByteArray pcm = QByteArray::fromBase64(packet.value("payload").toString().toLatin1());
#ifdef USE_FFMPEG
    if (packet.value("codec").toString() == QStringLiteral("opus") && m_opusReady) {
        pcm = m_opusDecoder->decodeToPcmS16le(pcm);
    }
#endif
    if (!pcm.isEmpty()) {
        m_lastPlayedAudioSeq[senderId] = seq;
        m_audioOutputDevice->write(pcm);
    }
}

void MediaClient::handleVideoFrame(const QJsonObject &packet, bool screenShare)
{
    const qint64 senderId = jsonInt64(packet.value("user_id"));
    const int seq = packet.value("rtp_seq").toInt(packet.value("seq").toInt());
    const int chunkIndex = packet.value("chunk_index").toInt();
    const int chunkCount = packet.value("chunk_count").toInt();
    if (senderId <= 0 || seq <= 0 || chunkIndex < 0 || chunkCount <= 0 || chunkIndex >= chunkCount || chunkCount > 64) {
        return;
    }

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    cleanupVideoAssemblies(now);

    const QString streamType = packet.value("stream_type").toString(screenShare ? QStringLiteral("screen") : QStringLiteral("video"));
    const QString renderKey = QStringLiteral("%1:%2").arg(senderId).arg(streamType);
    const quint32 seqValue = static_cast<quint32>(seq);
    if (m_lastRenderedVideoSeq.contains(renderKey) && seqValue <= m_lastRenderedVideoSeq.value(renderKey)) {
        return;
    }

    const QString key = QStringLiteral("%1:%2:%3").arg(senderId).arg(streamType).arg(seq);
    if (!m_videoAssemblies.contains(key)) {
        VideoFrameAssembly assembly;
        assembly.chunkCount = chunkCount;
        assembly.receivedCount = 0;
        assembly.chunks = QList<QByteArray>();
        for (int i = 0; i < chunkCount; ++i) {
            assembly.chunks.append(QByteArray());
        }
        assembly.updatedAtMs = now;
        m_videoAssemblies.insert(key, assembly);
    }

    VideoFrameAssembly assembly = m_videoAssemblies.value(key);
    if (assembly.chunkCount != chunkCount) {
        m_videoAssemblies.remove(key);
        return;
    }
    if (assembly.chunks.at(chunkIndex).isEmpty()) {
        assembly.chunks[chunkIndex] = QByteArray::fromBase64(packet.value("payload").toString().toLatin1());
        assembly.receivedCount++;
    }
    assembly.updatedAtMs = now;

    if (assembly.receivedCount < assembly.chunkCount) {
        m_videoAssemblies.insert(key, assembly);
        return;
    }

    QByteArray jpeg;
    for (int i = 0; i < assembly.chunkCount; ++i) {
        jpeg.append(assembly.chunks.at(i));
    }
    m_videoAssemblies.remove(key);

    QImage image;
    const QString codec = packet.value("codec").toString(QStringLiteral("jpeg"));
#ifdef USE_FFMPEG
    if (codec == QStringLiteral("h264") && m_h264Decoder->isOpen()) {
        image = m_h264Decoder->decode(jpeg);
    } else if ((codec == QStringLiteral("h265") || codec == QStringLiteral("hevc")) && m_h265Decoder->isOpen()) {
        image = m_h265Decoder->decode(jpeg);
    } else
#endif
    if (codec == QStringLiteral("jpeg") || codec == QStringLiteral("jpg")) {
        image.loadFromData(jpeg, "JPG");
    }

    if (!image.isNull()) {
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        m_lastRenderedVideoSeq[renderKey] = seqValue;
        if (!screenShare && now - m_lastRemoteVideoStatusMs > 3000) {
            m_lastRemoteVideoStatusMs = now;
            emit statusMessage(zh("e5b7b2e694b6e588b0e8bf9ce7a88be8a786e9a291efbc9a75736572202531").arg(senderId));
        }
        emit remoteVideoFrameReceived(senderId, image, screenShare);
    }
}

void MediaClient::cleanupVideoAssemblies(qint64 nowMs)
{
    QList<QString> expired;
    for (QMap<QString, VideoFrameAssembly>::const_iterator it = m_videoAssemblies.constBegin(); it != m_videoAssemblies.constEnd(); ++it) {
        if (nowMs - it.value().updatedAtMs > kVideoAssemblyTimeoutMs) {
            expired.append(it.key());
        }
    }
    for (int i = 0; i < expired.size(); ++i) {
        m_videoAssemblies.remove(expired.at(i));
    }
}



