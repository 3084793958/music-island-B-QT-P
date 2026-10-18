#include "ffmpeg_abi.h"

namespace FfmpegABI
{
// 默认按 FFmpeg 4.x 走，实际加载后由 Ffmpeg_Loader 覆盖
int g_avutilMajor = 56;

void *streamCodecpar(void *stream)
{
    if (isV4())
    {
        return static_cast<AVStream_v4 *>(stream)->codecpar;
    }
    else
    {
        return static_cast<AVStream_v5 *>(stream)->codecpar;
    }
}
AVRational streamTimeBase(void *stream)
{
    if (isV4())
    {
        return static_cast<AVStream_v4 *>(stream)->time_base;
    }
    return static_cast<AVStream_v5 *>(stream)->time_base;
}
int64_t streamDuration(void *stream)
{
    if (isV4())
    {
        return static_cast<AVStream_v4 *>(stream)->duration;
    }
    return static_cast<AVStream_v5 *>(stream)->duration;
}
unsigned int formatNbStreams(void *fmtCtx)
{
    if (!fmtCtx)
    {
        return 0;
    }
    if (isV4())
    {
        return static_cast<AVFormatContext_v4 *>(fmtCtx)->nb_streams;
    }
    return static_cast<AVFormatContext_v5 *>(fmtCtx)->nb_streams;
}
void *formatStream(void *fmtCtx, int index)
{
    if (!fmtCtx || index < 0)
    {
        return nullptr;
    }
    if (isV4())
    {
        auto *ctx = static_cast<AVFormatContext_v4 *>(fmtCtx);
        if (static_cast<unsigned int>(index) >= ctx->nb_streams)
        {
            return nullptr;
        }
        return ctx->streams[index];
    }
    auto *ctx = static_cast<AVFormatContext_v5 *>(fmtCtx);
    if (static_cast<unsigned int>(index) >= ctx->nb_streams)
    {
        return nullptr;
    }
    return ctx->streams[index];
}
int64_t formatDuration(void *fmtCtx)
{
    if (!fmtCtx)
    {
        return 0;
    }
    if (isV4())
    {
        return static_cast<AVFormatContext_v4 *>(fmtCtx)->duration;
    }
    return static_cast<AVFormatContext_v5 *>(fmtCtx)->duration;
}
int codecparCodecType(void *par)
{
    if (isV4())
    {
        return static_cast<AVCodecParameters_v4 *>(par)->codec_type;
    }
    return static_cast<AVCodecParameters_v5 *>(par)->codec_type;
}
int codecparSampleRate(void *par)
{
    if (isV4())
    {
        return static_cast<AVCodecParameters_v4 *>(par)->sample_rate;
    }
    return static_cast<AVCodecParameters_v5 *>(par)->sample_rate;
}
int codecparCodecId(void *par)
{
    if (isV4())
    {
        return static_cast<AVCodecParameters_v4 *>(par)->codec_id;
    }
    return static_cast<AVCodecParameters_v5 *>(par)->codec_id;
}
int codecparChannels(void *par)
{
    if (isV4())
    {
        return static_cast<AVCodecParameters_v4 *>(par)->channels;
    }
    return static_cast<AVCodecParameters_v5 *>(par)->ch_layout.nb_channels;
}
uint64_t codecparChannelLayout(void *par)
{
    if (isV4())
    {
        return static_cast<AVCodecParameters_v4 *>(par)->channel_layout;
    }
    return static_cast<AVCodecParameters_v5 *>(par)->ch_layout.u.mask;
}
int codecparFormat(void *par)
{
    if (isV4())
    {
        return static_cast<AVCodecParameters_v4 *>(par)->format;
    }
    return static_cast<AVCodecParameters_v5 *>(par)->format;
}
int codecparWidth(void *par)
{
    if (isV4())
    {
        return static_cast<AVCodecParameters_v4 *>(par)->width;
    }
    return static_cast<AVCodecParameters_v5 *>(par)->width;
}
int codecparHeight(void *par)
{
    if (isV4())
    {
        return static_cast<AVCodecParameters_v4 *>(par)->height;
    }
    return static_cast<AVCodecParameters_v5 *>(par)->height;
}
uint8_t *codecparExtradata(void *par)
{
    if (isV4())
    {
        return static_cast<AVCodecParameters_v4 *>(par)->extradata;
    }
    return static_cast<AVCodecParameters_v5 *>(par)->extradata;
}
int codecparExtradataSize(void *par)
{
    if (isV4())
    {
        return static_cast<AVCodecParameters_v4 *>(par)->extradata_size;
    }
    return static_cast<AVCodecParameters_v5 *>(par)->extradata_size;
}
uint8_t **frameData(void *frame)
{
    return static_cast<AVFrame_Common *>(frame)->data;
}
int *frameLinesize(void *frame)
{
    return static_cast<AVFrame_Common *>(frame)->linesize;
}
int frameWidth(void *frame)
{
    return static_cast<AVFrame_Common *>(frame)->width;
}
int frameHeight(void *frame)
{
    return static_cast<AVFrame_Common *>(frame)->height;
}
int frameNbSamples(void *frame)
{
    return static_cast<AVFrame_Common *>(frame)->nb_samples;
}
int frameFormat(void *frame)
{
    return static_cast<AVFrame_Common *>(frame)->format;
}
int64_t framePts(void *frame)
{
    return static_cast<AVFrame_Common *>(frame)->pts;
}
int frameSampleRate(void *frame)
{
    return static_cast<AVFrame_Common *>(frame)->sample_rate;
}
int frameChannels(void *frame)
{
    if (isV4())
    {
        return static_cast<AVFrame_v4 *>(frame)->channels;
    }
    return static_cast<AVFrame_v5 *>(frame)->ch_layout.nb_channels;
}
uint64_t frameChannelLayout(void *frame)
{
    if (isV4())
    {
        return static_cast<AVFrame_v4 *>(frame)->channel_layout;
    }
    return static_cast<AVFrame_v5 *>(frame)->ch_layout.u.mask;
}
int channelsFromMask(uint64_t mask)
{
    int count = 0;
    while (mask)
    {
        count += (mask & 1ULL);
        mask >>= 1;
    }
    return count;
}

}
