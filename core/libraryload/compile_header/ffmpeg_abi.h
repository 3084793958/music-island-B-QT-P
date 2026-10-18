#ifndef FFMPEG_ABI_H
#define FFMPEG_ABI_H

#include "ffmpeg_internal_types.h"

namespace FfmpegABI
{
// FFmpeg 版本判定：以 avutil major 为准
//   56 → FFmpeg 4.x
//   57 → FFmpeg 5.x
//   58 → FFmpeg 6.x
//   59 → FFmpeg 7.x
extern int g_avutilMajor;

inline void setAvutilMajor(int major)
{
    g_avutilMajor = major;
}
inline int avutilMajor()
{
    return g_avutilMajor;
}
inline bool isV4()
{
    return g_avutilMajor < 57;
}
inline bool isV5()
{
    return g_avutilMajor == 57;
}
inline bool isV6()
{
    return g_avutilMajor >= 58;
}

// ---------- AVStream ----------
void *streamCodecpar(void *stream);
AVRational streamTimeBase(void *stream);
int64_t streamDuration(void *stream);

// ---------- AVFormatContext ----------
unsigned int formatNbStreams(void *fmtCtx);
void *formatStream(void *fmtCtx, int index);
int64_t formatDuration(void *fmtCtx);

// ---------- AVCodecParameters ----------
int codecparCodecId(void *par);
int codecparCodecType(void *par);
int codecparSampleRate(void *par);
int codecparChannels(void *par);
uint64_t codecparChannelLayout(void *par);
int codecparFormat(void *par);
int codecparWidth(void *par);
int codecparHeight(void *par);
uint8_t *codecparExtradata(void *par);
int codecparExtradataSize(void *par);

// ---------- AVFrame ----------
uint8_t **frameData(void *frame);
int *frameLinesize(void *frame);
int frameWidth(void *frame);
int frameHeight(void *frame);
int frameNbSamples(void *frame);
int frameFormat(void *frame);
int64_t framePts(void *frame);
int frameSampleRate(void *frame);
int frameChannels(void *frame);
uint64_t frameChannelLayout(void *frame);

// 从 mask 推断声道数（备用）
int channelsFromMask(uint64_t mask);

}

#endif // FFMPEG_ABI_H
