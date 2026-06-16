#ifndef MEDIACLIENT_H
#define MEDIACLIENT_H

#include <QObject>
#include <QAudioFormat>
#include <QByteArray>
#include <QCamera>
#include <QHostAddress>
#include <QImage>
#include <QList>
#include <QMap>
#include "apitypes.h"

class QAudioInput;
class QAudioOutput;
class QCamera;
class QCameraViewfinder;
class QIODevice;
class QTimer;
class QUdpSocket;
class QVideoFrame;
class QVideoProbe;

#ifdef USE_FFMPEG
class FFmpegVideoEncoder;
class FFmpegVideoDecoder;
class FFmpegOpusEncoder;
class FFmpegOpusDecoder;
#endif

class MediaClient : public QObject
{
    Q_OBJECT

public:
    explicit MediaClient(QObject *parent = 0);
    ~MediaClient();

    void connectToMediaServer(const MediaServerEndpoint &endpoint, qint64 meetingId, qint64 userId);
    void disconnectFromMediaServer();
    void setAudioEnabled(bool enabled);
    void setVideoEnabled(bool enabled);
    void setScreenShareEnabled(bool enabled);
    void setVideoViewfinder(QCameraViewfinder *viewfinder);

    bool audioEnabled() const;
    bool videoEnabled() const;
    bool screenShareEnabled() const;
    bool connected() const;

signals:
    void connectedChanged(bool connected);
    void localMediaStateChanged(bool audioEnabled, bool videoEnabled);
    void remoteVideoFrameReceived(qint64 userId, const QImage &image, bool screenShare);
    void statusMessage(const QString &message);

private:
    struct VideoFrameAssembly
    {
        int chunkCount;
        int receivedCount;
        QList<QByteArray> chunks;
        qint64 updatedAtMs;
    };

    quint32 makeSsrc(const QString &streamType) const;
    qint64 rtpTimestamp() const;
    void fillRtpFields(QJsonObject *packet,
                       const QString &streamType,
                       const QString &codec,
                       quint32 sequence,
                       qint64 timestamp,
                       int payloadType) const;
    void startAudioInput();
    void stopAudioInput();
    void startAudioOutput();
    void stopAudioOutput();
    void startCamera();
    void stopCamera();
    void startScreenShare();
    void stopScreenShare();
    void sendMediaStatePacket();
    void sendAudioPacket(const QByteArray &pcm);
    void sendVideoPacket(const QByteArray &jpeg);
    void sendEncodedVideoPacket(const QByteArray &encoded, const QString &codec, int width, int height);
    void sendImagePacket(const QByteArray &jpeg, const QString &type, int width, int height);
    void handleAudioFrame(const QJsonObject &packet);
    void handleVideoFrame(const QJsonObject &packet, bool screenShare);
    void cleanupVideoAssemblies(qint64 nowMs);

private slots:
    void sendKeepAlive();
    void onAudioInputReady();
    void onCameraError(QCamera::Error error);
    void onVideoFrameProbed(const QVideoFrame &frame);
    void captureAndSendScreen();
    void readPendingDatagrams();

private:
    MediaServerEndpoint m_endpoint;
    QHostAddress m_mediaAddress;
    qint64 m_meetingId;
    qint64 m_userId;
    bool m_connected;
    bool m_audioEnabled;
    bool m_videoEnabled;
    bool m_screenShareEnabled;
    QCameraViewfinder *m_viewfinder;
    QCamera *m_camera;
    QVideoProbe *m_videoProbe;
    QAudioFormat m_audioFormat;
    QAudioInput *m_audioInput;
    QIODevice *m_audioDevice;
    QAudioOutput *m_audioOutput;
    QIODevice *m_audioOutputDevice;
    QUdpSocket *m_udpSocket;
    QTimer *m_keepAliveTimer;
    QTimer *m_screenShareTimer;
    quint32 m_audioSequence;
    quint32 m_videoSequence;
    qint64 m_lastVideoSentMs;
    qint64 m_lastVideoStatusMs;
    qint64 m_lastRemoteVideoStatusMs;
    QMap<QString, VideoFrameAssembly> m_videoAssemblies;
    QMap<QString, quint32> m_lastRenderedVideoSeq;
    QMap<qint64, quint32> m_lastPlayedAudioSeq;
#ifdef USE_FFMPEG
    FFmpegVideoEncoder *m_videoEncoder;
    FFmpegVideoDecoder *m_h264Decoder;
    FFmpegVideoDecoder *m_h265Decoder;
    FFmpegOpusEncoder *m_opusEncoder;
    FFmpegOpusDecoder *m_opusDecoder;
    bool m_ffmpegVideoReady;
    bool m_opusReady;
#endif
};

#endif


