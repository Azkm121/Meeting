#ifndef MEDIACLIENT_H
#define MEDIACLIENT_H

#include <QObject>
#include <QHostAddress>
#include "apitypes.h"

class QAudioInput;
class QCamera;
class QCameraViewfinder;
class QIODevice;
class QTimer;
class QUdpSocket;

class MediaClient : public QObject
{
    Q_OBJECT

public:
    explicit MediaClient(QObject *parent = 0);

    void connectToMediaServer(const MediaServerEndpoint &endpoint, qint64 meetingId, qint64 userId);
    void disconnectFromMediaServer();
    void setAudioEnabled(bool enabled);
    void setVideoEnabled(bool enabled);
    void setVideoViewfinder(QCameraViewfinder *viewfinder);

    bool audioEnabled() const;
    bool videoEnabled() const;
    bool connected() const;

signals:
    void connectedChanged(bool connected);
    void localMediaStateChanged(bool audioEnabled, bool videoEnabled);
    void statusMessage(const QString &message);

private:
    void startAudioInput();
    void stopAudioInput();
    void startCamera();
    void stopCamera();
    void sendMediaStatePacket();

private slots:
    void sendKeepAlive();

private:
    MediaServerEndpoint m_endpoint;
    QHostAddress m_mediaAddress;
    qint64 m_meetingId;
    qint64 m_userId;
    bool m_connected;
    bool m_audioEnabled;
    bool m_videoEnabled;
    QCameraViewfinder *m_viewfinder;
    QCamera *m_camera;
    QAudioInput *m_audioInput;
    QIODevice *m_audioDevice;
    QUdpSocket *m_udpSocket;
    QTimer *m_keepAliveTimer;
};

#endif
