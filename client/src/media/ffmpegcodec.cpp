#include "ffmpegcodec.h"

#ifdef USE_FFMPEG

#include <QDebug>
#include <QMap>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavutil/channel_layout.h>
#include <libavutil/imgutils.h>
#include <libavutil/opt.h>
#include <libavutil/samplefmt.h>
#include <libswscale/swscale.h>
}

struct FFmpegVideoEncoder::Private
{
    AVCodecContext *ctx;
    AVFrame *frame;
    AVPacket *packet;
    SwsContext *sws;
    int width;
    int height;
    int64_t pts;

    Private() : ctx(0), frame(0), packet(0), sws(0), width(0), height(0), pts(0) {}
};

struct FFmpegVideoDecoder::Private
{
    AVCodecContext *ctx;
    AVFrame *frame;
    AVPacket *packet;
    SwsContext *sws;

    Private() : ctx(0), frame(0), packet(0), sws(0) {}
};

struct FFmpegOpusEncoder::Private
{
    AVCodecContext *ctx;
    AVFrame *frame;
    AVPacket *packet;
    int frameBytes;
    int64_t pts;

    Private() : ctx(0), frame(0), packet(0), frameBytes(0), pts(0) {}
};

struct FFmpegOpusDecoder::Private
{
    AVCodecContext *ctx;
    AVFrame *frame;
    AVPacket *packet;

    Private() : ctx(0), frame(0), packet(0) {}
};

static void fillMonoLayout(AVChannelLayout *layout)
{
    av_channel_layout_default(layout, 1);
}

FFmpegVideoEncoder::FFmpegVideoEncoder() : d(new Private) {}

FFmpegVideoEncoder::~FFmpegVideoEncoder()
{
    close();
    delete d;
}

bool FFmpegVideoEncoder::openH264(int width, int height, int fps, int bitrate)
{
    return openByName("libx264", width, height, fps, bitrate) ||
           openByName("h264", width, height, fps, bitrate);
}

bool FFmpegVideoEncoder::openH265(int width, int height, int fps, int bitrate)
{
    return openByName("libx265", width, height, fps, bitrate) ||
           openByName("hevc", width, height, fps, bitrate);
}

bool FFmpegVideoEncoder::openByName(const char *codecName, int width, int height, int fps, int bitrate)
{
    close();
    const AVCodec *codec = avcodec_find_encoder_by_name(codecName);
    if (!codec) {
        return false;
    }

    d->ctx = avcodec_alloc_context3(codec);
    d->frame = av_frame_alloc();
    d->packet = av_packet_alloc();
    if (!d->ctx || !d->frame || !d->packet) {
        close();
        return false;
    }

    d->ctx->width = width;
    d->ctx->height = height;
    d->ctx->time_base = AVRational{1, fps};
    d->ctx->framerate = AVRational{fps, 1};
    d->ctx->pix_fmt = AV_PIX_FMT_YUV420P;
    d->ctx->bit_rate = bitrate;
    d->ctx->gop_size = fps;
    d->ctx->max_b_frames = 0;
    av_opt_set(d->ctx->priv_data, "preset", "ultrafast", 0);
    av_opt_set(d->ctx->priv_data, "tune", "zerolatency", 0);

    if (avcodec_open2(d->ctx, codec, 0) < 0) {
        close();
        return false;
    }

    d->frame->format = d->ctx->pix_fmt;
    d->frame->width = width;
    d->frame->height = height;
    if (av_frame_get_buffer(d->frame, 32) < 0) {
        close();
        return false;
    }

    d->width = width;
    d->height = height;
    d->pts = 0;
    return true;
}

bool FFmpegVideoEncoder::isOpen() const
{
    return d->ctx != 0;
}

QByteArray FFmpegVideoEncoder::encode(const QImage &image)
{
    if (!isOpen() || image.isNull()) {
        return QByteArray();
    }

    QImage rgb = image.convertToFormat(QImage::Format_RGB888)
                    .scaled(d->width, d->height, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    if (av_frame_make_writable(d->frame) < 0) {
        return QByteArray();
    }

    d->sws = sws_getCachedContext(d->sws,
                                  rgb.width(),
                                  rgb.height(),
                                  AV_PIX_FMT_RGB24,
                                  d->width,
                                  d->height,
                                  AV_PIX_FMT_YUV420P,
                                  SWS_FAST_BILINEAR,
                                  0,
                                  0,
                                  0);
    if (!d->sws) {
        return QByteArray();
    }

    const uint8_t *srcSlice[1] = { rgb.constBits() };
    int srcStride[1] = { rgb.bytesPerLine() };
    sws_scale(d->sws, srcSlice, srcStride, 0, rgb.height(), d->frame->data, d->frame->linesize);
    d->frame->pts = d->pts++;

    if (avcodec_send_frame(d->ctx, d->frame) < 0) {
        return QByteArray();
    }

    QByteArray out;
    while (avcodec_receive_packet(d->ctx, d->packet) == 0) {
        out.append(reinterpret_cast<const char *>(d->packet->data), d->packet->size);
        av_packet_unref(d->packet);
    }
    return out;
}

void FFmpegVideoEncoder::close()
{
    if (d->sws) {
        sws_freeContext(d->sws);
        d->sws = 0;
    }
    if (d->packet) {
        av_packet_free(&d->packet);
    }
    if (d->frame) {
        av_frame_free(&d->frame);
    }
    if (d->ctx) {
        avcodec_free_context(&d->ctx);
    }
}

FFmpegVideoDecoder::FFmpegVideoDecoder() : d(new Private) {}

FFmpegVideoDecoder::~FFmpegVideoDecoder()
{
    close();
    delete d;
}

bool FFmpegVideoDecoder::openH264()
{
    return openById(AV_CODEC_ID_H264);
}

bool FFmpegVideoDecoder::openH265()
{
    return openById(AV_CODEC_ID_HEVC);
}

bool FFmpegVideoDecoder::openById(int codecId)
{
    close();
    const AVCodec *codec = avcodec_find_decoder(static_cast<AVCodecID>(codecId));
    if (!codec) {
        return false;
    }
    d->ctx = avcodec_alloc_context3(codec);
    d->frame = av_frame_alloc();
    d->packet = av_packet_alloc();
    if (!d->ctx || !d->frame || !d->packet || avcodec_open2(d->ctx, codec, 0) < 0) {
        close();
        return false;
    }
    return true;
}

bool FFmpegVideoDecoder::isOpen() const
{
    return d->ctx != 0;
}

QImage FFmpegVideoDecoder::decode(const QByteArray &packet)
{
    if (!isOpen() || packet.isEmpty()) {
        return QImage();
    }

    av_packet_unref(d->packet);
    if (av_new_packet(d->packet, packet.size()) < 0) {
        return QImage();
    }
    memcpy(d->packet->data, packet.constData(), packet.size());
    if (avcodec_send_packet(d->ctx, d->packet) < 0) {
        return QImage();
    }

    if (avcodec_receive_frame(d->ctx, d->frame) != 0) {
        return QImage();
    }

    QImage image(d->frame->width, d->frame->height, QImage::Format_RGB888);
    d->sws = sws_getCachedContext(d->sws,
                                  d->frame->width,
                                  d->frame->height,
                                  static_cast<AVPixelFormat>(d->frame->format),
                                  d->frame->width,
                                  d->frame->height,
                                  AV_PIX_FMT_RGB24,
                                  SWS_FAST_BILINEAR,
                                  0,
                                  0,
                                  0);
    if (!d->sws) {
        return QImage();
    }
    uint8_t *dstSlice[1] = { image.bits() };
    int dstStride[1] = { image.bytesPerLine() };
    sws_scale(d->sws, d->frame->data, d->frame->linesize, 0, d->frame->height, dstSlice, dstStride);
    return image.copy();
}

void FFmpegVideoDecoder::close()
{
    if (d->sws) {
        sws_freeContext(d->sws);
        d->sws = 0;
    }
    if (d->packet) {
        av_packet_free(&d->packet);
    }
    if (d->frame) {
        av_frame_free(&d->frame);
    }
    if (d->ctx) {
        avcodec_free_context(&d->ctx);
    }
}

FFmpegOpusEncoder::FFmpegOpusEncoder() : d(new Private) {}

FFmpegOpusEncoder::~FFmpegOpusEncoder()
{
    close();
    delete d;
}

bool FFmpegOpusEncoder::open(int sampleRate, int channels, int bitrate)
{
    close();
    if (channels != 1) {
        return false;
    }
    const AVCodec *codec = avcodec_find_encoder_by_name("libopus");
    if (!codec) {
        return false;
    }
    d->ctx = avcodec_alloc_context3(codec);
    d->frame = av_frame_alloc();
    d->packet = av_packet_alloc();
    if (!d->ctx || !d->frame || !d->packet) {
        close();
        return false;
    }
    d->ctx->sample_rate = sampleRate;
    d->ctx->sample_fmt = AV_SAMPLE_FMT_S16;
    d->ctx->bit_rate = bitrate;
    d->ctx->time_base = AVRational{1, sampleRate};
    fillMonoLayout(&d->ctx->ch_layout);
    if (avcodec_open2(d->ctx, codec, 0) < 0) {
        close();
        return false;
    }
    d->frame->format = d->ctx->sample_fmt;
    d->frame->sample_rate = d->ctx->sample_rate;
    av_channel_layout_copy(&d->frame->ch_layout, &d->ctx->ch_layout);
    d->frame->nb_samples = d->ctx->frame_size > 0 ? d->ctx->frame_size : 960;
    if (av_frame_get_buffer(d->frame, 0) < 0) {
        close();
        return false;
    }
    d->frameBytes = d->frame->nb_samples * channels * 2;
    d->pts = 0;
    return true;
}

bool FFmpegOpusEncoder::isOpen() const
{
    return d->ctx != 0;
}

QByteArray FFmpegOpusEncoder::encodePcmS16le(const QByteArray &pcm)
{
    if (!isOpen() || pcm.size() < d->frameBytes) {
        return QByteArray();
    }
    if (av_frame_make_writable(d->frame) < 0) {
        return QByteArray();
    }
    memcpy(d->frame->data[0], pcm.constData(), d->frameBytes);
    d->frame->pts = d->pts;
    d->pts += d->frame->nb_samples;
    if (avcodec_send_frame(d->ctx, d->frame) < 0) {
        return QByteArray();
    }
    QByteArray out;
    while (avcodec_receive_packet(d->ctx, d->packet) == 0) {
        out.append(reinterpret_cast<const char *>(d->packet->data), d->packet->size);
        av_packet_unref(d->packet);
    }
    return out;
}

void FFmpegOpusEncoder::close()
{
    if (d->packet) {
        av_packet_free(&d->packet);
    }
    if (d->frame) {
        av_frame_free(&d->frame);
    }
    if (d->ctx) {
        avcodec_free_context(&d->ctx);
    }
}

FFmpegOpusDecoder::FFmpegOpusDecoder() : d(new Private) {}

FFmpegOpusDecoder::~FFmpegOpusDecoder()
{
    close();
    delete d;
}

bool FFmpegOpusDecoder::open(int sampleRate, int channels)
{
    close();
    Q_UNUSED(sampleRate);
    Q_UNUSED(channels);
    const AVCodec *codec = avcodec_find_decoder(AV_CODEC_ID_OPUS);
    if (!codec) {
        return false;
    }
    d->ctx = avcodec_alloc_context3(codec);
    d->frame = av_frame_alloc();
    d->packet = av_packet_alloc();
    if (!d->ctx || !d->frame || !d->packet || avcodec_open2(d->ctx, codec, 0) < 0) {
        close();
        return false;
    }
    return true;
}

bool FFmpegOpusDecoder::isOpen() const
{
    return d->ctx != 0;
}

QByteArray FFmpegOpusDecoder::decodeToPcmS16le(const QByteArray &packet)
{
    if (!isOpen() || packet.isEmpty()) {
        return QByteArray();
    }
    av_packet_unref(d->packet);
    if (av_new_packet(d->packet, packet.size()) < 0) {
        return QByteArray();
    }
    memcpy(d->packet->data, packet.constData(), packet.size());
    if (avcodec_send_packet(d->ctx, d->packet) < 0) {
        return QByteArray();
    }
    if (avcodec_receive_frame(d->ctx, d->frame) != 0 || d->frame->format != AV_SAMPLE_FMT_S16) {
        return QByteArray();
    }
    const int bytes = av_samples_get_buffer_size(0,
                                                 d->frame->ch_layout.nb_channels,
                                                 d->frame->nb_samples,
                                                 static_cast<AVSampleFormat>(d->frame->format),
                                                 1);
    return QByteArray(reinterpret_cast<const char *>(d->frame->data[0]), bytes);
}

void FFmpegOpusDecoder::close()
{
    if (d->packet) {
        av_packet_free(&d->packet);
    }
    if (d->frame) {
        av_frame_free(&d->frame);
    }
    if (d->ctx) {
        avcodec_free_context(&d->ctx);
    }
}

#endif
