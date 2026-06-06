#ifndef FFMPEGCODEC_H
#define FFMPEGCODEC_H

#include <QByteArray>
#include <QImage>

#ifdef USE_FFMPEG

class FFmpegVideoEncoder
{
public:
    FFmpegVideoEncoder();
    ~FFmpegVideoEncoder();

    bool openH264(int width, int height, int fps, int bitrate);
    bool openH265(int width, int height, int fps, int bitrate);
    bool isOpen() const;
    QByteArray encode(const QImage &image);
    void close();

private:
    bool openByName(const char *codecName, int width, int height, int fps, int bitrate);

private:
    struct Private;
    Private *d;
};

class FFmpegVideoDecoder
{
public:
    FFmpegVideoDecoder();
    ~FFmpegVideoDecoder();

    bool openH264();
    bool openH265();
    bool isOpen() const;
    QImage decode(const QByteArray &packet);
    void close();

private:
    bool openById(int codecId);

private:
    struct Private;
    Private *d;
};

class FFmpegOpusEncoder
{
public:
    FFmpegOpusEncoder();
    ~FFmpegOpusEncoder();

    bool open(int sampleRate, int channels, int bitrate);
    bool isOpen() const;
    QByteArray encodePcmS16le(const QByteArray &pcm);
    void close();

private:
    struct Private;
    Private *d;
};

class FFmpegOpusDecoder
{
public:
    FFmpegOpusDecoder();
    ~FFmpegOpusDecoder();

    bool open(int sampleRate, int channels);
    bool isOpen() const;
    QByteArray decodeToPcmS16le(const QByteArray &packet);
    void close();

private:
    struct Private;
    Private *d;
};

#endif

#endif
