#include "multimedia_loader.h"
#include "compile_header/ffmpeg_player.h"
#include "compile_header/ffmpeg_audio_decoder.h"
#include "ffmpeg_loader.h"
#include "compile_header/ffmpeg_abi.h"
#include "pulse_loader.h"
#include "alsa_loader.h"
#include "global_loader.h"

#include <QMetaObject>
#include <QThread>
#include <QByteArray>

#include <thread>
#include <chrono>
#include <cstring>
#include <cstddef>
#include <new>
#include <vector>
#include <cmath>

#include "compile_header/ffmpeg_internal_types.h"

#include "utils/readable_mapped.h"

#ifndef AVSEEK_FLAG_BACKWARD
#define AVSEEK_FLAG_BACKWARD 1
#endif

#ifndef AVERROR_EAGAIN
#define AVERROR_EAGAIN  (-11)
#endif
#ifndef AVERROR_EOF
#define AVERROR_EOF     (-541478725)
#endif

#ifdef USE_PLATFORM_WIN32
#include "core/tools/pulse/wasapi_player.h"
#endif

// 允许音量超过 100%,上限 300%
static constexpr int kMaxVolumePercent = 300;

std::atomic<Multimedia_Loader *> Multimedia_Loader::m_instance{nullptr};
std::mutex Multimedia_Loader::m_mutex;

// ============================================================
// 检查 [addr, addr+len) 是否落在进程已映射的内存中
//
// 使用 mincore(2),不实际解引用,因此绝不会触发 SIGSEGV。
// ============================================================
// ============================================================
// 从 AVCodec 读取 id
//
// AVCodec 前几个字段(4.x/5.x/6.x/7.x 一致):
//   const char *name;      // offset 0
//   const char *long_name; // offset 8
//   int type;              // offset 16
//   int id;                // offset 20
// ============================================================
static int readCodecIdFromCodec(void *codec)
{
    // [patch:fix_arch]
    // 原先硬编码 +20 假设 LP64 (x86_64 / aarch64),在 ILP32 上为 +12。
    // 用 offsetof 让编译器按当前平台自动计算,兼容 i386 / arm32 / x86_64 / aarch64。
    if (!codec)
    {
        return -1;
    }
    int id = -1;
    memcpy(&id, static_cast<const uint8_t *>(codec) + offsetof(AVCodec, id), sizeof(int));
    return id;
}
// ============================================================
// 在 AVStream 中查找 codecpar
//
// 不同 FFmpeg 小版本的 AVStream 布局存在细微差异,codecpar 偏移不稳定。
// 为避免依赖具体版本,扫描 AVStream 前 512 字节的指针槽,对每个槽位做三重校验:
//   1. 用 mincore(2) 检查指针指向的内存是否真的已映射
//   2. 读候选内存前 4 字节,要求 codec_type ∈ [0,4]
//   3. 要求 codec_id == expectedCodecId
//
// 条件 3 中 codec_id 是唯一的具体数值,随机指针满足的概率可以忽略。
// ============================================================
static void *findCodecparInStream(void *stream, int expectedCodecId)
{
    if (!stream || expectedCodecId <= 0)
    {
        return nullptr;
    }

    const uint8_t *raw = static_cast<const uint8_t *>(stream);
    const int searchLimit = 512;
    // [patch:fix_arch]
    // 原先 += 8 假设 64 位指针,在 ILP32 上会跳槽一半。用 sizeof(void*) 自动适配。
    const int ptrStride = static_cast<int>(sizeof(void *));

    for (int off = 0; off <= searchLimit - ptrStride; off += ptrStride)
    {
        void *candidate = nullptr;
        memcpy(&candidate, raw + off, sizeof(void *));

        if (!candidate)
        {
            continue;
        }

        if (!isReadableMapped(candidate, 8))
        {
            continue;
        }

        int candType = -1;
        int candId = -1;
        memcpy(&candType, static_cast<const uint8_t *>(candidate) + 0, sizeof(int));
        memcpy(&candId,   static_cast<const uint8_t *>(candidate) + 4, sizeof(int));

        if (candType < 0 || candType > 4)
        {
            continue;
        }

        if (candId == expectedCodecId)
        {
            return candidate;
        }
    }

    return nullptr;
}
Multimedia_Loader *Multimedia_Loader::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new Multimedia_Loader();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void Multimedia_Loader::cleanup()
{
    Multimedia_Loader *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}
Multimedia_Loader::Multimedia_Loader(QObject *parent)
    : QObject(parent)
{
    loadLibrary();
}
Multimedia_Loader::~Multimedia_Loader()
{}
int Multimedia_Loader::loadLibrary(bool force)
{
    return Global_Loader::mergeLoadResults({Ffmpeg_Loader::instance()->loadLibrary(force),
                                            Pulse_Loader::instance()->loadLibrary(force),
                                            Alsa_Loader::instance()->loadLibrary(force)});
}
bool Multimedia_Loader::isLoaded() const
{
    return Ffmpeg_Loader::instance()->isLoaded();
}
P_Version Multimedia_Loader::loader_version()
{
    return P_Version{0, 0, 1};
}
static qint64 ffRescaleMs(int64_t ts, AVRational tb)
{
    if (ts == AV_NOPTS_VALUE)
    {
        return 0;
    }
    return ts * tb.num * 1000 / tb.den;
}
static void invokeInGuiThread(std::function<void()> fn)
{
    auto *loader = Multimedia_Loader::instance();
    if (!loader)
    {
        return;
    }
    QMetaObject::invokeMethod(loader, std::move(fn), Qt::QueuedConnection);
}
static void fireStateChanged(Ffmpeg_Player *p, int state)
{
    if (!p || !p->stateCb)
    {
        return;
    }
    auto cb = p->stateCb;
    invokeInGuiThread([cb, state]()
    {
        cb(state);
    });
}
static void firePositionChanged(Ffmpeg_Player *p, qint64 pos)
{
    if (!p || !p->positionCb)
    {
        return;
    }
    auto cb = p->positionCb;
    invokeInGuiThread([cb, pos]()
    {
        cb(pos);
    });
}
static void fireMediaStatusChanged(Ffmpeg_Player *p, int status)
{
    if (!p || !p->mediaStatusCb)
    {
        return;
    }
    auto cb = p->mediaStatusCb;
    invokeInGuiThread([cb, status]()
    {
        cb(status);
    });
}
static void fireCurrentIndexChanged(Ffmpeg_Player *p, int index)
{
    if (!p || !p->currentIndexCb)
    {
        return;
    }
    auto cb = p->currentIndexCb;
    invokeInGuiThread([cb, index]()
    {
        cb(index);
    });
}
static void updatePosition(Ffmpeg_Player *p, qint64 pos)
{
    if (!p)
    {
        return;
    }
    p->position = pos;

    qint64 old = p->maxPositionSeen.loadRelaxed();
    while (pos > old)
    {
        if (p->maxPositionSeen.testAndSetRelaxed(old, pos))
        {
            break;
        }
        old = p->maxPositionSeen.loadRelaxed();
    }

    auto now = std::chrono::steady_clock::now();
    auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                         now - p->lastPositionCbTime).count();
    if (elapsedMs < 1000)
    {
        return;
    }
    p->lastPositionCbTime = now;

    firePositionChanged(p, pos);
}
// ============================================================
// 音频输出(不涉及 Ffmpeg_Loader 私有成员,保持文件级 static)
// ============================================================
static void closeAudioOutput(Ffmpeg_Player *p)
{
    if (p->backend == Ffmpeg_Audio_Backend::Pulse && p->pulseSimple)
    {
#ifdef USE_PLATFORM_WIN32
        Wasapi_Player::close(p);
#else
        int err = 0;
        Pulse_Loader::instance()->pa_simple_drain(p->pulseSimple, &err);
        Pulse_Loader::instance()->pa_simple_free(p->pulseSimple);
        p->pulseSimple = nullptr;
#endif
    }
    else if (p->backend == Ffmpeg_Audio_Backend::Alsa && p->alsaPcm)
    {
        Alsa_Loader::instance()->snd_pcm_drain(p->alsaPcm);
        Alsa_Loader::instance()->snd_pcm_close(p->alsaPcm);
        p->alsaPcm = nullptr;
    }
    p->backend = Ffmpeg_Audio_Backend::None;
}

static bool openAudioOutput(Ffmpeg_Player *p, int sampleRate, int channels)
{
    p->audioSampleRate = sampleRate;
    p->audioChannels = channels;

#ifdef USE_PLATFORM_WIN32
    if (Wasapi_Player::open(p, sampleRate, channels))
    {
        p->backend = Ffmpeg_Audio_Backend::Pulse;
        return true;
    }
    return false;
#else
    auto *pulse = Pulse_Loader::instance();
    if (pulse->isLoaded())
    {
        int err = 0;
        pa_sample_spec ss;
        ss.format = PA_SAMPLE_S16LE;
        ss.rate = static_cast<uint32_t>(sampleRate);
        ss.channels = static_cast<uint8_t>(channels);
        pa_simple *simple = pulse->pa_simple_new(nullptr,
                                                 "Easy_Desktop",
                                                 PA_STREAM_PLAYBACK,
                                                 nullptr,
                                                 "video-playback",
                                                 &ss,
                                                 nullptr,
                                                 nullptr,
                                                 &err);
        if (simple)
        {
            p->pulseSimple = simple;
            p->backend = Ffmpeg_Audio_Backend::Pulse;
            return true;
        }
    }

    auto *alsa = Alsa_Loader::instance();
    if (alsa->isLoaded())
    {
        snd_pcm_t *pcm = nullptr;
        if (alsa->snd_pcm_open(&pcm, "default", SND_PCM_STREAM_PLAYBACK, 0) < 0)
        {
            return false;
        }
        snd_pcm_hw_params_t *params = nullptr;
        if (alsa->snd_pcm_hw_params_malloc(&params) < 0)
        {
            alsa->snd_pcm_close(pcm);
            return false;
        }
        alsa->snd_pcm_hw_params_any(pcm, params);
        alsa->snd_pcm_hw_params_set_access(pcm, params, SND_PCM_ACCESS_RW_INTERLEAVED);
        alsa->snd_pcm_hw_params_set_format(pcm, params, SND_PCM_FORMAT_S16_LE);
        alsa->snd_pcm_hw_params_set_channels(pcm, params, static_cast<unsigned int>(channels));
        unsigned int rate = static_cast<unsigned int>(sampleRate);
        int dir = 0;
        alsa->snd_pcm_hw_params_set_rate_near(pcm, params, &rate, &dir);
        alsa->snd_pcm_hw_params(pcm, params);
        alsa->snd_pcm_hw_params_free(params);
        alsa->snd_pcm_prepare(pcm);
        p->alsaPcm = pcm;
        p->backend = Ffmpeg_Audio_Backend::Alsa;
        p->audioSampleRate = static_cast<int>(rate);
        return true;
    }
    return false;
#endif // USE_PLATFORM_WIN32
}
static void writeAudioData(Ffmpeg_Player *p, const void *data, size_t frames)
{
    if (!data || frames == 0 || p->audioChannels <= 0)
    {
        return;
    }

    int vol = p->volume.load();
    if (vol < 0)
    {
        vol = 0;
    }
    if (vol > kMaxVolumePercent)
    {
        vol = kMaxVolumePercent;
    }

    size_t totalSamples = frames * static_cast<size_t>(p->audioChannels);
    const void *writePtr = data;

    // 音量不等于 100% 时统一走增益路径:小于 100% 衰减,大于 100% 放大(有钳制)
    if (vol != 100)
    {
        thread_local std::vector<int16_t> tmpBuf;
        if (tmpBuf.size() < totalSamples)
        {
            tmpBuf.resize(totalSamples);
        }
        const int16_t *src = static_cast<const int16_t *>(data);
        float gain = static_cast<float>(vol) / 100.0f;
        for (size_t i = 0; i < totalSamples; ++i)
        {
            int32_t v = static_cast<int32_t>(static_cast<float>(src[i]) * gain);
            if (v > 32767)
            {
                v = 32767;
            }
            if (v < -32768)
            {
                v = -32768;
            }
            tmpBuf[i] = static_cast<int16_t>(v);
        }
        writePtr = tmpBuf.data();
    }

    if (p->backend == Ffmpeg_Audio_Backend::Pulse && p->pulseSimple)
    {
#ifdef USE_PLATFORM_WIN32
        Wasapi_Player::write(p, writePtr, frames);
#else
        int err = 0;
        size_t bytes = totalSamples * 2;
        Pulse_Loader::instance()->pa_simple_write(p->pulseSimple, writePtr, bytes, &err);
#endif
    }
    else if (p->backend == Ffmpeg_Audio_Backend::Alsa && p->alsaPcm)
    {
        Alsa_Loader::instance()->snd_pcm_writei(p->alsaPcm, writePtr, frames);
    }
}

// FFmpeg 中断回调：abort 时返回非 0，中断阻塞的网络 IO
static int ffmpegInterruptCallback(void *opaque)
{
    auto *p = static_cast<Ffmpeg_Player *>(opaque);
    if (!p)
    {
        return 0;
    }
    return p->abort.load() ? 1 : 0;
}

// 判断 av_read_frame 的返回值是否为真正的 EOF
static bool isRealEOF(int ret)
{
    return ret == AVERROR_EOF;
}

// 判断返回值是否为可重试的网络/IO 错误
static bool isRetryableError(int ret)
{
    // EAGAIN 表示暂时无数据，重试
    if (ret == AVERROR_EAGAIN)
    {
        return true;
    }
    // ETIMEDOUT / ECONNRESET / EIO 等 IO 错误
    if (ret == -ETIMEDOUT || ret == -ECONNRESET || ret == -EIO || ret == -EPIPE)
    {
        return true;
    }
    // 其他负数错误也尝试重试
    if (ret < 0)
    {
        return true;
    }
    return false;
}
static QString buildAtempoChain(double totalTempo)
{
    const double kMin = 0.5;
    const double kMax = 100.0;

    if (totalTempo <= 0.0)
    {
        totalTempo = 1.0;
    }
    if (totalTempo < kMin)
    {
        totalTempo = kMin;
    }
    if (totalTempo > kMax)
    {
        totalTempo = kMax;
    }

    int stages = 1;
    if (totalTempo < kMin)
    {
        stages = static_cast<int>(::ceil(std::log(totalTempo) / std::log(kMin)));
    }
    else if (totalTempo > kMax)
    {
        stages = static_cast<int>(::ceil(std::log(totalTempo) / std::log(kMax)));
    }
    if (stages < 1)
    {
        stages = 1;
    }

    double perStage = ::pow(totalTempo, 1.0 / static_cast<double>(stages));
    if (perStage < kMin)
    {
        perStage = kMin;
    }
    if (perStage > kMax)
    {
        perStage = kMax;
    }

    QString result;
    for (int i = 0; i < stages; ++i)
    {
        if (i > 0)
        {
            result += ",";
        }
        result += QString("atempo=%1").arg(perStage, 0, 'f', 6);
    }
    return result;
}
// ============================================================
// 类内静态辅助函数(需要访问 Ffmpeg_Loader 私有成员,通过 friend 权限)
// ============================================================
bool Multimedia_Loader::applyCodecparToContext(void *avctx, void *par)
{
    if (!avctx || !par)
    {
        return false;
    }

    auto *ff = Ffmpeg_Loader::instance();
    if (!ff->m_avcodec_parameters_to_context)
    {
        return false;
    }

    int ret = ff->m_avcodec_parameters_to_context(avctx, par);
    if (ret < 0)
    {
        return false;
    }

    return true;
}
bool Multimedia_Loader::buildAudioFilterGraph(Ffmpeg_Player *p, int inSampleRate, int inChannels, int abufferFmt)
{
    auto *ff = Ffmpeg_Loader::instance();
    if (!ff->m_avfilter_graph_alloc
        || !ff->m_avfilter_graph_create_filter
        || !ff->m_avfilter_graph_parse_ptr
        || !ff->m_avfilter_graph_config
        || !ff->m_avfilter_get_by_name
        || !ff->m_avfilter_link
        || !ff->m_avfilter_inout_free)
    {
        return false;
    }

    p->filterGraph = ff->m_avfilter_graph_alloc();
    if (!p->filterGraph)
    {
        return false;
    }

    uint64_t inLayoutMask = (inChannels == 1)
                            ? AV_CH_LAYOUT_MONO
                            : AV_CH_LAYOUT_STEREO;

    double pitch = p->pitch.load();
    double rate = p->playbackRate.load();
    if (pitch < 0.5)
    {
        pitch = 0.5;
    }
    if (pitch > 2.0)
    {
        pitch = 2.0;
    }
    if (rate < 0.25)
    {
        rate = 0.25;
    }
    if (rate > 4.0)
    {
        rate = 4.0;
    }

    bool pitchIsDefault = (::fabs(pitch - 1.0) < 1e-4);
    bool rateIsDefault = (::fabs(rate - 1.0) < 1e-4);

    int pitchRate = static_cast<int>(inSampleRate * pitch);
    if (pitchRate <= 0)
    {
        pitchRate = inSampleRate;
    }

    double totalTempo = rate / pitch;
    if (totalTempo < 0.5)
    {
        totalTempo = 0.5;
    }
    if (totalTempo > 100.0)
    {
        totalTempo = 100.0;
    }

    const AVFilter *bufSrc = static_cast<const AVFilter *>(
        ff->m_avfilter_get_by_name("abuffer"));
    const AVFilter *bufSink = static_cast<const AVFilter *>(
        ff->m_avfilter_get_by_name("abuffersink"));
    if (!bufSrc || !bufSink)
    {
        return false;
    }

    char bufArgs[256];
    snprintf(bufArgs, sizeof(bufArgs),
             "time_base=1/%d:sample_rate=%d:sample_fmt=%d:channel_layout=0x%llx",
             inSampleRate, inSampleRate, abufferFmt,
             static_cast<unsigned long long>(inLayoutMask));

    p->srcCtx = nullptr;
    if (ff->m_avfilter_graph_create_filter(&p->srcCtx, const_cast<AVFilter *>(bufSrc), "in",
                                           bufArgs, nullptr, p->filterGraph) < 0)
    {
        return false;
    }

    p->sinkCtx = nullptr;
    if (ff->m_avfilter_graph_create_filter(&p->sinkCtx, const_cast<AVFilter *>(bufSink), "out",
                                           nullptr, nullptr, p->filterGraph) < 0)
    {
        return false;
    }

    QString middle;
    if (pitchIsDefault && rateIsDefault)
    {
        middle = QString("aresample=%1,aformat=sample_fmts=s16:channel_layouts=stereo")
                     .arg(p->audioSampleRate);
    }
    else
    {
        QString atempoChain = buildAtempoChain(totalTempo);
        middle = QString("asetrate=%1,%2,aresample=%3,aformat=sample_fmts=s16:channel_layouts=stereo")
                     .arg(pitchRate)
                     .arg(atempoChain)
                     .arg(p->audioSampleRate);
    }

    QByteArray middleUtf8 = middle.toUtf8();

    AVFilterInOut *inputs = nullptr;
    AVFilterInOut *outputs = nullptr;
    if (ff->m_avfilter_graph_parse_ptr(p->filterGraph,
                                       middleUtf8.constData(),
                                       reinterpret_cast<void **>(&inputs),
                                       reinterpret_cast<void **>(&outputs),
                                       nullptr) < 0)
    {
        if (ff->m_avfilter_inout_free)
        {
            ff->m_avfilter_inout_free(reinterpret_cast<void **>(&inputs));
            ff->m_avfilter_inout_free(reinterpret_cast<void **>(&outputs));
        }
        return false;
    }

    bool linkOk = true;
    if (inputs)
    {
        if (ff->m_avfilter_link(p->srcCtx, 0,
                                inputs->filter_ctx, static_cast<unsigned int>(inputs->pad_idx)) < 0)
        {
            linkOk = false;
        }
    }
    if (linkOk && outputs)
    {
        if (ff->m_avfilter_link(outputs->filter_ctx, static_cast<unsigned int>(outputs->pad_idx),
                                p->sinkCtx, 0) < 0)
        {
            linkOk = false;
        }
    }
    if (ff->m_avfilter_inout_free)
    {
        ff->m_avfilter_inout_free(reinterpret_cast<void **>(&inputs));
        ff->m_avfilter_inout_free(reinterpret_cast<void **>(&outputs));
    }
    if (!linkOk)
    {
        return false;
    }

    if (ff->m_avfilter_graph_config(p->filterGraph, nullptr) < 0)
    {
        return false;
    }
    return true;
}
void Multimedia_Loader::freeAudioFilterGraph(Ffmpeg_Player *p)
{
    auto *ff = Ffmpeg_Loader::instance();
    if (p->filterGraph && ff->m_avfilter_graph_free)
    {
        ff->m_avfilter_graph_free(&p->filterGraph);
    }
    p->filterGraph = nullptr;
    p->srcCtx = nullptr;
    p->sinkCtx = nullptr;
}
void Multimedia_Loader::fillMeasuredDuration(Ffmpeg_Player *p, void *fmt)
{
    if (!p || !fmt)
    {
        return;
    }

    auto *ff = Ffmpeg_Loader::instance();

    unsigned int nStreams = FfmpegABI::formatNbStreams(fmt);
    int64_t bestUs = 0;

    AVRational usQ;
    usQ.num = 1;
    usQ.den = AV_TIME_BASE;

    for (unsigned int i = 0; i < nStreams; ++i)
    {
        void *st = FfmpegABI::formatStream(fmt, static_cast<int>(i));
        if (!st)
        {
            continue;
        }
        int64_t d = FfmpegABI::streamDuration(st);
        if (d <= 0 || d == AV_NOPTS_VALUE)
        {
            continue;
        }
        AVRational tb = FfmpegABI::streamTimeBase(st);
        if (tb.num <= 0 || tb.den <= 0)
        {
            continue;
        }
        int64_t us = 0;
        if (ff->m_av_rescale_q)
        {
            us = ff->m_av_rescale_q(d, tb, usQ);
        }
        else
        {
            us = d * tb.num * AV_TIME_BASE / tb.den;
        }
        if (us > bestUs)
        {
            bestUs = us;
        }
    }

    if (bestUs <= 0)
    {
        int64_t dur = FfmpegABI::formatDuration(fmt);
        if (dur > 0 && dur != AV_NOPTS_VALUE)
        {
            bestUs = dur;
        }
    }

    if (bestUs > 0)
    {
        qint64 ms = bestUs / 1000;
        qint64 old = p->measuredDurationMs.loadRelaxed();
        while (ms > old)
        {
            if (p->measuredDurationMs.testAndSetRelaxed(old, ms))
            {
                break;
            }
            old = p->measuredDurationMs.loadRelaxed();
        }
    }
}
void Multimedia_Loader::cleanupCurrentEntry(Ffmpeg_Player *p)
{
    if (!p)
    {
        return;
    }
    closeAudioOutput(p);
    {
        std::lock_guard<std::mutex> lock(p->filterMutex);
        freeAudioFilterGraph(p);
    }
    auto *ff = Ffmpeg_Loader::instance();
    if (p->videoCtx)
    {
        ff->m_avcodec_free_context(&p->videoCtx);
    }
    if (p->audioCtx)
    {
        ff->m_avcodec_free_context(&p->audioCtx);
    }
    if (p->fmtCtx)
    {
        ff->m_avformat_close_input(&p->fmtCtx);
    }
    p->audioCodec = nullptr;
    p->videoStream = -1;
    p->audioStream = -1;
}
void Multimedia_Loader::closePlayer(Ffmpeg_Player *p)
{
    if (!p)
    {
        return;
    }
    p->abort = true;

    if (p->decodeThread.joinable())
    {
        p->decodeThread.join();
    }

    cleanupCurrentEntry(p);
}
// ============================================================
// 等待循环:EOF / 列表结束 / 播完暂停时的公共逻辑
//
// 线程不退出,持续轮询以下两种恢复条件:
//   - seekRequested = true: 用户拖动进度条
//   - paused = false:      用户按播放键
// 二者之一发生时:
//   - 设置 restartSameEntryPending = true,让外层循环保留 seek 目标
//   - 若是"按播放键"恢复,额外设置 seekTargetMs = 0 从头开始
// 返回值:
//   true  = 应回到外层循环重开当前条目
//   false = 应直接 return(abort 被触发)
// ============================================================
static bool waitForUserResume(Ffmpeg_Player *p)
{
    while (!p->abort)
    {
        if (p->seekRequested.load())
        {
            p->restartSameEntryPending = true;
            p->mediaStatus = Multimedia_Loader::LoadingMedia;
            fireMediaStatusChanged(p, p->mediaStatus.load());
            return true;
        }
        if (!p->paused.load())
        {
            // 按播放键:从头开始
            p->seekTargetMs = 0;
            p->seekRequested = true;
            p->restartSameEntryPending = true;
            p->mediaStatus = Multimedia_Loader::LoadingMedia;
            fireMediaStatusChanged(p, p->mediaStatus.load());
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    return false;
}
void Multimedia_Loader::decodeThreadFunc(Ffmpeg_Player *p)
{
    auto *ff = Ffmpeg_Loader::instance();

    if (!ff->isLoaded()
        || !ff->m_avformat_open_input
        || !ff->m_avformat_find_stream_info
        || !ff->m_av_find_best_stream
        || !ff->m_av_read_frame
        || !ff->m_av_packet_alloc
        || !ff->m_av_packet_unref
        || !ff->m_av_frame_alloc
        || !ff->m_avcodec_send_packet
        || !ff->m_avcodec_receive_frame)
    {
        p->mediaStatus = Multimedia_Loader::InvalidMedia;
        p->state = Multimedia_Loader::StoppedState;
        fireStateChanged(p, p->state.load());
        fireMediaStatusChanged(p, p->mediaStatus.load());
        return;
    }

    while (!p->abort)
    {
        int curIdx = p->currentIndex.load();
        QUrl url;
        {
            std::lock_guard<std::mutex> lock(p->playlistMutex);
            if (curIdx < 0 || curIdx >= p->playlist.size())
            {
                p->mediaStatus = Multimedia_Loader::InvalidMedia;
                p->state = Multimedia_Loader::StoppedState;
                fireStateChanged(p, p->state.load());
                fireMediaStatusChanged(p, p->mediaStatus.load());
                return;
            }
            url = p->playlist[curIdx];
        }

        const bool keepSeek = p->restartSameEntryPending.exchange(false);

        p->videoClockReset = true;
        p->firstFrameDecoded = false;
        p->filterRebuildRequested = false;

        if (!keepSeek)
        {
            p->seekRequested = false;
            p->audioClock = 0;
            p->position = 0;
            p->maxPositionSeen = 0;
            p->measuredDurationMs = 0;
        }

        p->lastPositionCbTime = std::chrono::steady_clock::time_point{};

        fireCurrentIndexChanged(p, curIdx);

        // ============================================================
        // 打开文件（带 interrupt_callback 和超时字典）
        // ============================================================
        void *fmt = nullptr;

        // 用 avformat_alloc_context 创建上下文并设置中断回调
        if (ff->m_avformat_alloc_context)
        {
            AVFormatContext *fmtRaw = static_cast<AVFormatContext *>(
                ff->m_avformat_alloc_context());
            if (fmtRaw)
            {
                fmtRaw->interrupt_callback.callback = &ffmpegInterruptCallback;
                fmtRaw->interrupt_callback.opaque = p;
                fmt = fmtRaw;
            }
        }

        QByteArray urlBytes = url.toString().toUtf8();

        // 设置超时字典（兜底保护，单位微秒）
        AVDictionary *openOpts = nullptr;
        void **openOptsSlot = reinterpret_cast<void **>(&openOpts);

        if (ff->m_av_dict_set)
        {
            ff->m_av_dict_set(openOptsSlot, "timeout", "10000000", 0);
            ff->m_av_dict_set(openOptsSlot, "rw_timeout", "10000000", 0);
            if (url.scheme().startsWith(QStringLiteral("http")))
            {
                QString httpHeaders = QStringLiteral("Referer: https://music.163.com/\r\n")
                        + QStringLiteral("User-Agent: Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0 Safari/537.36\r\n");
                ff->m_av_dict_set(openOptsSlot, "headers", httpHeaders.toUtf8().constData(), 0);
            }
        }

        int openRet = ff->m_avformat_open_input(&fmt, urlBytes.constData(), nullptr, openOptsSlot);
        if (openOpts && ff->m_av_dict_free)
        {
            ff->m_av_dict_free(openOptsSlot);
        }

        if (openRet < 0)
        {
            p->mediaStatus = Multimedia_Loader::InvalidMedia;
            p->state = Multimedia_Loader::StoppedState;
            fireStateChanged(p, p->state.load());
            fireMediaStatusChanged(p, p->mediaStatus.load());
            return;
        }
        p->fmtCtx = fmt;

        if (ff->m_avformat_find_stream_info(fmt, nullptr) < 0)
        {
            cleanupCurrentEntry(p);
            p->mediaStatus = Multimedia_Loader::InvalidMedia;
            p->state = Multimedia_Loader::StoppedState;
            fireStateChanged(p, p->state.load());
            fireMediaStatusChanged(p, p->mediaStatus.load());
            return;
        }

        fillMeasuredDuration(p, fmt);

        void *videoCodec = nullptr;
        void *audioCodec = nullptr;
        p->videoStream = ff->m_av_find_best_stream(fmt, AVMEDIA_TYPE_VIDEO, -1, -1, &videoCodec, 0);
        p->audioStream = ff->m_av_find_best_stream(fmt, AVMEDIA_TYPE_AUDIO, -1, -1, &audioCodec, 0);

        // 视频解码器初始化
        if (p->videoStream >= 0 && videoCodec)
        {
            void *stream = FfmpegABI::formatStream(fmt, p->videoStream);
            const int expectedVideoCodecId = readCodecIdFromCodec(videoCodec);
            void *par = findCodecparInStream(stream, expectedVideoCodecId);

            if (!par)
            {
                p->videoStream = -1;
            }
            else
            {
                p->videoCtx = ff->m_avcodec_alloc_context3(videoCodec);
                if (!p->videoCtx)
                {
                    p->videoStream = -1;
                }
                else if (!applyCodecparToContext(p->videoCtx, par))
                {
                    ff->m_avcodec_free_context(&p->videoCtx);
                    p->videoStream = -1;
                }
                else
                {
                    if (ff->m_av_opt_set_q)
                    {
                        AVRational tb = FfmpegABI::streamTimeBase(stream);
                        ff->m_av_opt_set_q(p->videoCtx, "pkt_timebase", tb, 0);
                    }

                    if (ff->m_av_opt_set_int)
                    {
                        ff->m_av_opt_set_int(p->videoCtx, "threads", 0, 0);
                        ff->m_av_opt_set_int(p->videoCtx, "thread_type", 3, 0);
                    }

                    int openRet2 = ff->m_avcodec_open2(p->videoCtx, videoCodec, nullptr);
                    if (openRet2 < 0)
                    {
                        ff->m_avcodec_free_context(&p->videoCtx);
                        p->videoStream = -1;
                    }
                }
            }
        }
        else
        {
            p->videoStream = -1;
        }

        // 音频解码器初始化
        if (p->audioStream >= 0 && audioCodec)
        {
            void *stream = FfmpegABI::formatStream(fmt, p->audioStream);
            const int expectedAudioCodecId = readCodecIdFromCodec(audioCodec);
            void *par = findCodecparInStream(stream, expectedAudioCodecId);

            if (!par)
            {
                p->audioStream = -1;
            }
            else
            {
                p->audioCtx = ff->m_avcodec_alloc_context3(audioCodec);
                if (!p->audioCtx)
                {
                    p->audioStream = -1;
                }
                else if (!applyCodecparToContext(p->audioCtx, par))
                {
                    ff->m_avcodec_free_context(&p->audioCtx);
                    p->audioStream = -1;
                }
                else
                {
                    if (ff->m_av_opt_set_q)
                    {
                        AVRational tb = FfmpegABI::streamTimeBase(stream);
                        ff->m_av_opt_set_q(p->audioCtx, "pkt_timebase", tb, 0);
                    }
                    int openRet2 = ff->m_avcodec_open2(p->audioCtx, audioCodec, nullptr);
                    if (openRet2 < 0)
                    {
                        ff->m_avcodec_free_context(&p->audioCtx);
                        p->audioStream = -1;
                    }
                    else
                    {
                        p->audioCodec = audioCodec;

                        int sr = FfmpegABI::codecparSampleRate(par);
                        if (sr <= 0)
                        {
                            sr = 44100;
                        }
                        int ch = FfmpegABI::codecparChannels(par);
                        if (ch <= 0)
                        {
                            ch = 2;
                        }
                        uint64_t layout = FfmpegABI::codecparChannelLayout(par);
                        if (layout == 0)
                        {
                            layout = (ch == 1) ? AV_CH_LAYOUT_MONO : AV_CH_LAYOUT_STEREO;
                        }
                        int abufferFmt = -1;
                        AVCodec *codecObj = static_cast<AVCodec *>(audioCodec);
                        if (codecObj && codecObj->sample_fmts && codecObj->sample_fmts[0] >= 0)
                        {
                            abufferFmt = codecObj->sample_fmts[0];
                        }
                        if (abufferFmt < 0)
                        {
                            abufferFmt = AV_SAMPLE_FMT_FLTP;
                        }
                        p->inSampleRate = sr;
                        p->inChannels = ch;
                        p->abufferFmt = abufferFmt;
                        p->inChannelLayout = static_cast<int>(layout);

                        openAudioOutput(p, sr, 2);
                        {
                            std::lock_guard<std::mutex> lock(p->filterMutex);
                            buildAudioFilterGraph(p, sr, ch, abufferFmt);
                        }
                    }
                }
            }
        }
        else
        {
            p->audioStream = -1;
        }

        void *packet = ff->m_av_packet_alloc();
        void *frame = ff->m_av_frame_alloc();
        void *sws = nullptr;
        void *filtFrame = ff->m_av_frame_alloc();
        std::vector<uint8_t> pcmBuf;

        int swsOutW = 0;
        int swsOutH = 0;

        std::chrono::steady_clock::time_point videoBaseWall;
        qint64 videoBasePts = 0;
        bool videoBaseValid = false;

        p->mediaStatus = Multimedia_Loader::LoadedMedia;
        if (p->paused)
        {
            p->state = Multimedia_Loader::StoppedState;
        }
        else
        {
            p->state = Multimedia_Loader::PlayingState;
        }
        fireStateChanged(p, p->state.load());
        fireMediaStatusChanged(p, p->mediaStatus.load());

        // ============================================================
        // 内层解码循环（带错误分类与重试）
        // ============================================================
        bool reachedEOF = false;

        while (!p->abort)
        {
            // 消费 seek 请求
            if (p->seekRequested.exchange(false))
            {
                qint64 target = p->seekTargetMs.loadRelaxed();
                int refStream = (p->videoStream >= 0) ? p->videoStream : p->audioStream;
                bool seekOk = false;

                if (refStream >= 0 && p->fmtCtx)
                {
                    AVRational tb = FfmpegABI::streamTimeBase(
                                        FfmpegABI::formatStream(p->fmtCtx, refStream));
                    if (tb.num > 0 && tb.den > 0)
                    {
                        int64_t ts = target * tb.den / (1000 * tb.num);
                        int seekRet = ff->m_avformat_seek_file(p->fmtCtx, refStream,
                                                               INT64_MIN, ts, INT64_MAX,
                                                               AVSEEK_FLAG_BACKWARD);
                        seekOk = (seekRet >= 0);
                    }
                }

                if (seekOk)
                {
                    if (p->videoCtx && ff->m_avcodec_flush_buffers)
                    {
                        ff->m_avcodec_flush_buffers(p->videoCtx);
                    }
                    if (p->audioCtx && ff->m_avcodec_flush_buffers)
                    {
                        ff->m_avcodec_flush_buffers(p->audioCtx);
                    }
                    p->videoClockReset = true;
                    p->firstFrameDecoded = false;
                    videoBaseValid = false;

                    {
                        std::lock_guard<std::mutex> lock(p->filterMutex);
                        freeAudioFilterGraph(p);
                        if (p->audioStream >= 0 && p->audioCtx)
                        {
                            buildAudioFilterGraph(p, p->inSampleRate, p->inChannels, p->abufferFmt);
                        }
                    }
                }
                // seek 失败则静默忽略，视频继续当前播放位置
            }

            // 消费滤镜重建请求
            if (p->filterRebuildRequested.load()
                && p->audioStream >= 0
                && p->audioCtx)
            {
                auto now = std::chrono::steady_clock::now();
                auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                                     now - p->lastRebuildTime).count();
                if (elapsedMs >= 80)
                {
                    p->filterRebuildRequested = false;
                    p->lastRebuildTime = now;

                    std::lock_guard<std::mutex> lock(p->filterMutex);
                    freeAudioFilterGraph(p);
                    buildAudioFilterGraph(p, p->inSampleRate, p->inChannels, p->abufferFmt);
                }
            }

            const bool needFirstFrame =
                p->paused.load()
                && !p->firstFrameDecoded.load()
                && p->videoStream >= 0
                && p->videoCtx != nullptr;

            if (p->paused && !needFirstFrame)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
                continue;
            }

            ff->m_av_packet_unref(packet);

            int ret = ff->m_av_read_frame(fmt, packet);

            if (ret < 0)
            {
                if (isRealEOF(ret))
                {
                    // 真正的 EOF
                    // 把 graph 内残留的 PCM 全部写出
                    {
                        std::lock_guard<std::mutex> lock(p->filterMutex);
                        if (p->filterGraph && p->srcCtx && ff->m_av_buffersrc_add_frame_flags)
                        {
                            ff->m_av_buffersrc_add_frame_flags(p->srcCtx, nullptr,
                                                               AV_BUFFERSRC_FLAG_KEEP_REF);
                            if (ff->m_av_buffersink_get_frame)
                            {
                                while (ff->m_av_buffersink_get_frame(p->sinkCtx, filtFrame) == 0)
                                {
                                    int samples = FfmpegABI::frameNbSamples(filtFrame);
                                    if (samples > 0 && p->audioSampleRate > 0)
                                    {
                                        int outCh = 2;
                                        size_t bytes = static_cast<size_t>(samples)
                                                       * static_cast<size_t>(outCh)
                                                       * 2U;
                                        if (pcmBuf.size() < bytes)
                                        {
                                            pcmBuf.resize(bytes);
                                        }
                                        memcpy(pcmBuf.data(),
                                               FfmpegABI::frameData(filtFrame)[0],
                                               bytes);
                                        writeAudioData(p, pcmBuf.data(),
                                                       static_cast<size_t>(samples));
                                    }
                                    ff->m_av_frame_unref(filtFrame);
                                }
                            }
                        }
                    }

                    p->lastPositionCbTime = std::chrono::steady_clock::time_point{};
                    firePositionChanged(p, p->position.loadRelaxed());

                    reachedEOF = true;
                    break;
                }
                else if (isRetryableError(ret) && !p->abort)
                {
                    // 网络/IO 错误，重试
                    int retry = p->retryCount.fetch_add(1) + 1;
                    if (retry > Ffmpeg_Player::kMaxRetries)
                    {
                        // 超过最大重试次数，放弃
                        p->mediaStatus = Multimedia_Loader::InvalidMedia;
                        p->state = Multimedia_Loader::StoppedState;
                        fireStateChanged(p, p->state.load());
                        fireMediaStatusChanged(p, p->mediaStatus.load());
                        return;
                    }

                    p->mediaStatus = Multimedia_Loader::StalledMedia;
                    fireMediaStatusChanged(p, p->mediaStatus.load());

                    // 等待 5 秒（分片睡眠以响应 abort）
                    for (int i = 0; i < Ffmpeg_Player::kRetryDelaySec * 10
                         && !p->abort; ++i)
                    {
                        std::this_thread::sleep_for(std::chrono::milliseconds(100));
                    }

                    if (p->abort)
                    {
                        return;
                    }

                    // 重试时无需重新打开文件，继续循环即可
                    // 但如果错误持续，最终会超过最大重试次数
                    continue;
                }
                else
                {
                    // 其他不可恢复错误
                    p->mediaStatus = Multimedia_Loader::InvalidMedia;
                    p->state = Multimedia_Loader::StoppedState;
                    fireStateChanged(p, p->state.load());
                    fireMediaStatusChanged(p, p->mediaStatus.load());
                    return;
                }
            }
            else
            {
                // 读包成功，重置重试计数
                p->retryCount = 0;
            }

            AVPacket *pkt = static_cast<AVPacket *>(packet);

            if (pkt->size <= 0 || !pkt->data)
            {
                ff->m_av_packet_unref(packet);
                continue;
            }

            if (p->videoStream >= 0 && pkt->stream_index == p->videoStream)
            {
                int sendRet = ff->m_avcodec_send_packet(p->videoCtx, packet);
                if (sendRet < 0 && sendRet != AVERROR_EAGAIN)
                {
                    ff->m_av_packet_unref(packet);
                    continue;
                }

                while (true)
                {
                    int recvRet = ff->m_avcodec_receive_frame(p->videoCtx, frame);
                    if (recvRet == AVERROR_EAGAIN || recvRet == AVERROR_EOF)
                    {
                        break;
                    }
                    if (recvRet < 0)
                    {
                        break;
                    }

                    int w = FfmpegABI::frameWidth(frame);
                    int h = FfmpegABI::frameHeight(frame);

                    if (w > 0 && h > 0)
                    {
                        if (!sws || w != swsOutW || h != swsOutH)
                        {
                            if (sws)
                            {
                                ff->m_sws_freeContext(sws);
                                sws = nullptr;
                            }
                            sws = ff->m_sws_getContext(w, h, FfmpegABI::frameFormat(frame),
                                                       w, h, 28 /* AV_PIX_FMT_BGRA */,
                                                       SWS_BILINEAR, nullptr, nullptr, nullptr);
                            swsOutW = w;
                            swsOutH = h;
                        }

                        if (sws)
                        {
                            QImage frameImage(swsOutW, swsOutH, QImage::Format_RGB32);

                            uint8_t *dst[4] = { frameImage.bits(), nullptr, nullptr, nullptr };
                            int dstStride[4] = {
                                static_cast<int>(frameImage.bytesPerLine()), 0, 0, 0
                            };
                            ff->m_sws_scale(sws,
                                            FfmpegABI::frameData(frame),
                                            FfmpegABI::frameLinesize(frame),
                                            0, h, dst, dstStride);

                            AVRational tb = FfmpegABI::streamTimeBase(
                                FfmpegABI::formatStream(fmt, p->videoStream));
                            qint64 pts = ffRescaleMs(FfmpegABI::framePts(frame), tb);
                            updatePosition(p, pts);

                            if (p->videoItem)
                            {
                                p->videoItem->setImageThreadSafe(std::move(frameImage));
                            }

                            if (needFirstFrame)
                            {
                                p->firstFrameDecoded = true;
                            }
                            else
                            {
                                if (p->videoClockReset.exchange(false))
                                {
                                    videoBaseValid = false;
                                }

                                double rate = p->playbackRate.load();
                                if (rate < 0.01)
                                {
                                    rate = 1.0;
                                }

                                if (!videoBaseValid)
                                {
                                    videoBaseWall = std::chrono::steady_clock::now();
                                    videoBasePts = pts;
                                    videoBaseValid = true;
                                }
                                else
                                {
                                    qint64 ptsDeltaMs = pts - videoBasePts;
                                    if (ptsDeltaMs < 0)
                                    {
                                        ptsDeltaMs = 0;
                                    }
                                    qint64 targetMs = static_cast<qint64>(
                                                          static_cast<double>(ptsDeltaMs) / rate);
                                    auto targetWall = videoBaseWall
                                                      + std::chrono::milliseconds(targetMs);

                                    auto now = std::chrono::steady_clock::now();
                                    auto lagMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                                                     now - targetWall).count();
                                    if (lagMs > 200)
                                    {
                                        videoBaseWall = now;
                                        videoBasePts = pts;
                                    }
                                    else if (now < targetWall)
                                    {
                                        constexpr qint64 kMaxSleepSlice = 50;
                                        while (!p->abort)
                                        {
                                            now = std::chrono::steady_clock::now();
                                            if (now >= targetWall)
                                            {
                                                break;
                                            }
                                            auto remaining =
                                                std::chrono::duration_cast<std::chrono::milliseconds>(
                                                    targetWall - now).count();
                                            if (remaining <= 0)
                                            {
                                                break;
                                            }
                                            auto sleepMs = (remaining < kMaxSleepSlice)
                                                           ? remaining : kMaxSleepSlice;
                                            std::this_thread::sleep_for(
                                                std::chrono::milliseconds(sleepMs));
                                        }
                                    }
                                }
                            }
                        }
                    }

                    ff->m_av_frame_unref(frame);
                }
            }
            else if (p->audioStream >= 0 && pkt->stream_index == p->audioStream)
            {
                int sendRet = ff->m_avcodec_send_packet(p->audioCtx, packet);
                if (sendRet < 0 && sendRet != AVERROR_EAGAIN)
                {
                    ff->m_av_packet_unref(packet);
                    continue;
                }

                while (true)
                {
                    int recvRet = ff->m_avcodec_receive_frame(p->audioCtx, frame);
                    if (recvRet == AVERROR_EAGAIN || recvRet == AVERROR_EOF)
                    {
                        break;
                    }
                    if (recvRet < 0)
                    {
                        break;
                    }

                    std::lock_guard<std::mutex> lock(p->filterMutex);

                    bool filterOK = (p->filterGraph && p->srcCtx && p->sinkCtx
                                     && ff->m_av_buffersrc_add_frame_flags
                                     && ff->m_av_buffersink_get_frame);

                    if (filterOK)
                    {
                        if (ff->m_av_buffersrc_add_frame_flags(p->srcCtx, frame,
                                                               AV_BUFFERSRC_FLAG_KEEP_REF) >= 0)
                        {
                            while (ff->m_av_buffersink_get_frame(p->sinkCtx, filtFrame) == 0)
                            {
                                int samples = FfmpegABI::frameNbSamples(filtFrame);
                                int outCh = 2;
                                size_t bytes = static_cast<size_t>(samples)
                                               * static_cast<size_t>(outCh)
                                               * 2U;
                                if (pcmBuf.size() < bytes)
                                {
                                    pcmBuf.resize(bytes);
                                }
                                memcpy(pcmBuf.data(), FfmpegABI::frameData(filtFrame)[0], bytes);
                                writeAudioData(p, pcmBuf.data(), static_cast<size_t>(samples));

                                double deltaMs = static_cast<double>(samples) * 1000.0
                                                 * p->playbackRate.load()
                                                 / static_cast<double>(p->audioSampleRate);
                                qint64 pts = p->audioClock.loadRelaxed()
                                             + static_cast<qint64>(deltaMs);
                                p->audioClock = pts;
                                if (p->videoStream < 0)
                                {
                                    updatePosition(p, pts);
                                }
                                ff->m_av_frame_unref(filtFrame);
                            }
                        }
                    }
                    else
                    {
                        qint64 pts = ffRescaleMs(
                            FfmpegABI::framePts(frame),
                            FfmpegABI::streamTimeBase(FfmpegABI::formatStream(fmt, p->audioStream)));
                        p->audioClock = pts;
                        if (p->videoStream < 0)
                        {
                            updatePosition(p, pts);
                        }
                    }
                    ff->m_av_frame_unref(frame);
                }
            }
            ff->m_av_packet_unref(packet);
        }

        // 清理当前条目
        if (sws)
        {
            ff->m_sws_freeContext(sws);
        }
        ff->m_av_frame_free(&frame);
        ff->m_av_frame_free(&filtFrame);
        ff->m_av_packet_free(&packet);

        cleanupCurrentEntry(p);

        if (p->abort)
        {
            return;
        }

        if (!reachedEOF)
        {
            p->mediaStatus = Multimedia_Loader::InvalidMedia;
            p->state = Multimedia_Loader::StoppedState;
            fireStateChanged(p, p->state.load());
            fireMediaStatusChanged(p, p->mediaStatus.load());
            return;
        }

        // 依据播放选项决定下一项（与之前一致）
        int option = p->playbackOption.load();
        int playlistSize = 0;
        {
            std::lock_guard<std::mutex> lock(p->playlistMutex);
            playlistSize = p->playlist.size();
        }

        int nextIdx = -1;
        bool continuePlaying = false;

        switch (option)
        {
            case 0:
            {
                p->paused = true;
                p->state = Multimedia_Loader::PausedState;
                p->mediaStatus = Multimedia_Loader::EndOfMedia;
                fireStateChanged(p, p->state.load());
                fireMediaStatusChanged(p, p->mediaStatus.load());

                if (!waitForUserResume(p))
                {
                    return;
                }
                continue;
            }
            case 1:
            {
                if (curIdx + 1 < playlistSize)
                {
                    nextIdx = curIdx + 1;
                    continuePlaying = true;
                }
                break;
            }
            case 2:
            {
                if (playlistSize > 0)
                {
                    nextIdx = (curIdx + 1) % playlistSize;
                    continuePlaying = true;
                }
                break;
            }
            case 3:
            {
                nextIdx = curIdx;
                continuePlaying = true;
                break;
            }
            case 4:
            {
                std::function<int(int)> ctrl;
                {
                    std::lock_guard<std::mutex> lock(p->playlistMutex);
                    ctrl = p->nextIndexController;
                }
                if (ctrl && playlistSize > 0)
                {
                    int target = ctrl(curIdx);
                    if (target < 0)
                    {
                        target = 0;
                    }
                    if (target >= playlistSize)
                    {
                        target = playlistSize - 1;
                    }
                    nextIdx = target;
                    continuePlaying = true;
                }
                break;
            }
            default:
            {
                break;
            }
        }

        if (!continuePlaying)
        {
            p->paused = true;
            p->state = Multimedia_Loader::PausedState;
            p->mediaStatus = Multimedia_Loader::EndOfMedia;
            fireStateChanged(p, p->state.load());
            fireMediaStatusChanged(p, p->mediaStatus.load());

            if (!waitForUserResume(p))
            {
                return;
            }
            continue;
        }

        p->currentIndex.store(nextIdx);
    }
}
void Multimedia_Loader::audioDecoderThreadFunc(Ffmpeg_Audio_Decoder *d, uint64_t gen)
{
    auto *ff = Ffmpeg_Loader::instance();

    if (!ff->isLoaded()
        || !ff->m_avformat_open_input
        || !ff->m_avformat_find_stream_info
        || !ff->m_av_find_best_stream
        || !ff->m_av_read_frame
        || !ff->m_av_packet_alloc
        || !ff->m_av_packet_unref
        || !ff->m_av_frame_alloc
        || !ff->m_avcodec_send_packet
        || !ff->m_avcodec_receive_frame)
    {
        QMetaObject::invokeMethod(d, [d, gen]()
        {
            if (d->generation.loadRelaxed() == gen && d->finishedCb)
            {
                d->finishedCb();
            }
        }, Qt::QueuedConnection);
        return;
    }

    void *fmt = nullptr;
    QByteArray nameBytes = d->fileName.toUtf8();
    if (ff->m_avformat_open_input(&fmt, nameBytes.constData(), nullptr, nullptr) < 0)
    {
        QMetaObject::invokeMethod(d, [d, gen]()
        {
            if (d->generation.loadRelaxed() == gen && d->finishedCb)
            {
                d->finishedCb();
            }
        }, Qt::QueuedConnection);
        return;
    }
    if (ff->m_avformat_find_stream_info(fmt, nullptr) < 0)
    {
        ff->m_avformat_close_input(&fmt);
        QMetaObject::invokeMethod(d, [d, gen]()
        {
            if (d->generation.loadRelaxed() == gen && d->finishedCb)
            {
                d->finishedCb();
            }
        }, Qt::QueuedConnection);
        return;
    }

    void *audioCodec = nullptr;
    int audioIdx = ff->m_av_find_best_stream(fmt, AVMEDIA_TYPE_AUDIO, -1, -1, &audioCodec, 0);
    if (audioIdx < 0 || !audioCodec)
    {
        ff->m_avformat_close_input(&fmt);
        QMetaObject::invokeMethod(d, [d, gen]()
        {
            if (d->generation.loadRelaxed() == gen && d->finishedCb)
            {
                d->finishedCb();
            }
        }, Qt::QueuedConnection);
        return;
    }

    void *stream = FfmpegABI::formatStream(fmt, audioIdx);
    const int expectedAudioCodecId = readCodecIdFromCodec(audioCodec);
    void *par = findCodecparInStream(stream, expectedAudioCodecId);

    if (!par)
    {
        ff->m_avformat_close_input(&fmt);
        QMetaObject::invokeMethod(d, [d, gen]()
        {
            if (d->generation.loadRelaxed() == gen && d->finishedCb)
            {
                d->finishedCb();
            }
        }, Qt::QueuedConnection);
        return;
    }

    void *ctx = ff->m_avcodec_alloc_context3(audioCodec);
    if (!applyCodecparToContext(ctx, par))
    {
        ff->m_avcodec_free_context(&ctx);
        ff->m_avformat_close_input(&fmt);
        QMetaObject::invokeMethod(d, [d, gen]()
        {
            if (d->generation.loadRelaxed() == gen && d->finishedCb)
            {
                d->finishedCb();
            }
        }, Qt::QueuedConnection);
        return;
    }

    AVRational stb = FfmpegABI::streamTimeBase(stream);
    if (ff->m_av_opt_set_q)
    {
        ff->m_av_opt_set_q(ctx, "pkt_timebase", stb, 0);
    }
    ff->m_avcodec_open2(ctx, audioCodec, nullptr);

    int authoritativeSampleRate = FfmpegABI::codecparSampleRate(par);
    if (authoritativeSampleRate <= 0)
    {
        authoritativeSampleRate = 48000;
    }
    int authoritativeChannels = FfmpegABI::codecparChannels(par);
    if (authoritativeChannels <= 0)
    {
        authoritativeChannels = 2;
    }
    uint64_t authoritativeLayout = FfmpegABI::codecparChannelLayout(par);
    if (authoritativeLayout == 0)
    {
        authoritativeLayout = (authoritativeChannels == 1)
                              ? AV_CH_LAYOUT_MONO
                              : AV_CH_LAYOUT_STEREO;
    }

    void *packet = ff->m_av_packet_alloc();
    void *frame = ff->m_av_frame_alloc();
    void *swr = nullptr;
    uint8_t *outBuf = nullptr;
    int outSamples = 0;
    int outChannels = 2;

    while (!d->abort.load())
    {
        ff->m_av_packet_unref(packet);
        if (ff->m_av_read_frame(fmt, packet) < 0)
        {
            break;
        }

        AVPacket *pkt = static_cast<AVPacket *>(packet);
        if (pkt->stream_index != audioIdx)
        {
            continue;
        }
        if (pkt->size <= 0 || !pkt->data)
        {
            continue;
        }

        int sendRet = ff->m_avcodec_send_packet(ctx, packet);
        if (sendRet < 0 && sendRet != AVERROR_EAGAIN)
        {
            continue;
        }

        while (true)
        {
            int recvRet = ff->m_avcodec_receive_frame(ctx, frame);
            if (recvRet == AVERROR_EAGAIN || recvRet == AVERROR_EOF)
            {
                break;
            }
            if (recvRet < 0)
            {
                break;
            }

            if (!swr)
            {
                int frameFormat = FfmpegABI::frameFormat(frame);
                swr = ff->m_swr_alloc_set_opts(nullptr,
                                               static_cast<int64_t>(AV_CH_LAYOUT_STEREO),
                                               AV_SAMPLE_FMT_FLT, authoritativeSampleRate,
                                               static_cast<int64_t>(authoritativeLayout),
                                               frameFormat, authoritativeSampleRate,
                                               0, nullptr);
                if (!swr)
                {
                    ff->m_av_frame_unref(frame);
                    break;
                }
                if (ff->m_swr_init(swr) < 0)
                {
                    ff->m_av_frame_unref(frame);
                    break;
                }
                outSamples = FfmpegABI::frameNbSamples(frame) * 2 + 512;
                ff->m_av_samples_alloc(&outBuf, nullptr, outChannels, outSamples,
                                       AV_SAMPLE_FMT_FLT, 0);
            }

            uint8_t **inData = FfmpegABI::frameData(frame);
            const uint8_t **inDataConst = const_cast<const uint8_t **>(inData);
            int nbIn = FfmpegABI::frameNbSamples(frame);
            int converted = ff->m_swr_convert(swr,
                                              &outBuf, outSamples,
                                              inDataConst,
                                              nbIn);
            if (converted > 0)
            {
                if (d->bufferReadyCb)
                {
                    int bytes = converted * outChannels * static_cast<int>(sizeof(float));
                    QByteArray ba(reinterpret_cast<const char *>(outBuf), bytes);
                    int sr = authoritativeSampleRate;
                    int ch = outChannels;
                    QMetaObject::invokeMethod(d, [d, gen, ba, sr, ch]()
                    {
                        if (d->generation.loadRelaxed() != gen)
                        {
                            return;
                        }
                        if (d->bufferReadyCb)
                        {
                            d->bufferReadyCb(ba, sr, ch, 32, 3 /* Float */);
                        }
                    }, Qt::QueuedConnection);
                }
            }
            ff->m_av_frame_unref(frame);
        }
    }

    QMetaObject::invokeMethod(d, [d, gen]()
    {
        if (d->generation.loadRelaxed() != gen)
        {
            return;
        }
        if (d->finishedCb)
        {
            d->finishedCb();
        }
    }, Qt::QueuedConnection);

    if (swr && ff->m_swr_free)
    {
        ff->m_swr_free(&swr);
    }
    if (outBuf)
    {
        ff->m_av_freep(&outBuf);
    }
    ff->m_av_frame_free(&frame);
    ff->m_av_packet_free(&packet);
    ff->m_avcodec_free_context(&ctx);
    ff->m_avformat_close_input(&fmt);
}
// ============================================================
// QMediaPlayer 替代
// ============================================================
void *Multimedia_Loader::createMediaPlayer(QObject *parent)
{
    auto *p = new Ffmpeg_Player();
    p->parent = parent;
    return p;
}
void Multimedia_Loader::destroyMediaPlayer(void *player)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (!p)
    {
        return;
    }
    closePlayer(p);
    delete p;
}
void Multimedia_Loader::playerSetMedia(void *player, const QUrl &url)
{
    QList<QUrl> list;
    list << url;
    playerSetPlaylist(player, list, 0);
}
void Multimedia_Loader::playerSetPlaylist(void *player, const QList<QUrl> &urls, int startIndex)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (!p)
    {
        return;
    }

    closePlayer(p);

    {
        std::lock_guard<std::mutex> lock(p->playlistMutex);
        p->playlist = urls;
    }

    if (startIndex < 0)
    {
        startIndex = 0;
    }
    if (!urls.isEmpty() && startIndex >= urls.size())
    {
        startIndex = urls.size() - 1;
    }

    p->currentIndex.store(startIndex);
    p->abort = false;
    p->paused = true;
    p->mediaStatus = Multimedia_Loader::LoadingMedia;
    p->state = Multimedia_Loader::StoppedState;
    p->position = 0;
    p->audioClock = 0;
    p->maxPositionSeen = 0;
    p->measuredDurationMs = 0;
    p->filterRebuildRequested = false;
    p->seekRequested = false;
    p->restartSameEntryPending = false;
    p->lastPositionCbTime = std::chrono::steady_clock::time_point{};
    p->firstFrameDecoded = false;
    p->videoClockReset = true;

    if (!urls.isEmpty())
    {
        p->decodeThread = std::thread(&Multimedia_Loader::decodeThreadFunc, p);
    }
}
void Multimedia_Loader::playerPlay(void *player)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (!p)
    {
        return;
    }
    p->paused = false;
    p->state = Multimedia_Loader::PlayingState;
    fireStateChanged(p, p->state.load());
}
void Multimedia_Loader::playerPause(void *player)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (!p)
    {
        return;
    }
    p->paused = true;
    p->state = Multimedia_Loader::PausedState;
    fireStateChanged(p, p->state.load());
}
void Multimedia_Loader::playerStop(void *player)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (!p)
    {
        return;
    }
    closePlayer(p);
    p->state = Multimedia_Loader::StoppedState;
    p->mediaStatus = Multimedia_Loader::NoMedia;
    p->maxPositionSeen = 0;
    p->measuredDurationMs = 0;
    fireStateChanged(p, p->state.load());
    fireMediaStatusChanged(p, p->mediaStatus.load());
}
void Multimedia_Loader::playerSetPosition(void *player, qint64 pos)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (!p)
    {
        return;
    }
    if (p->abort)
    {
        return;
    }

    // 方案 A:只写请求,不动 FFmpeg 上下文。
    // 线程可能正处于"EOF 后等待循环",此标记会被 waitForUserResume 检测到。
    p->seekTargetMs = pos;
    p->seekRequested = true;
    p->videoClockReset = true;

    p->audioClock = pos;
    p->position = pos;

    qint64 old = p->maxPositionSeen.loadRelaxed();
    qint64 cmp = pos;
    while (cmp > old)
    {
        if (p->maxPositionSeen.testAndSetRelaxed(old, cmp))
        {
            break;
        }
        old = p->maxPositionSeen.loadRelaxed();
    }

    p->lastPositionCbTime = std::chrono::steady_clock::time_point{};
    firePositionChanged(p, pos);
}
void Multimedia_Loader::playerSetVolume(void *player, int volume)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (!p)
    {
        return;
    }
    // 允许音量超过 100%,上限为 kMaxVolumePercent
    int newVolume = qBound(0, volume, kMaxVolumePercent);
    p->volume = newVolume;
}
void Multimedia_Loader::playerSetPlaybackRate(void *player, qreal rate)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (!p)
    {
        return;
    }
    qreal newRate = qBound(0.25, rate, 4.0);
    p->playbackRate = newRate;
    p->filterRebuildRequested = true;
    p->videoClockReset = true;
}
void Multimedia_Loader::playerSetPitch(void *player, qreal pitch)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (!p)
    {
        return;
    }
    qreal newPitch = qBound(0.5, pitch, 2.0);
    p->pitch = newPitch;
    p->filterRebuildRequested = true;
}
void Multimedia_Loader::playerSetPlaybackOption(void *player, int option)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (!p)
    {
        return;
    }
    if (option < 0)
    {
        option = 0;
    }
    if (option > 4)
    {
        option = 4;
    }
    p->playbackOption = option;
}
void Multimedia_Loader::playerSetNextIndexController(void *player, std::function<int(int)> controller)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (!p)
    {
        return;
    }
    std::lock_guard<std::mutex> lock(p->playlistMutex);
    p->nextIndexController = std::move(controller);
}
int Multimedia_Loader::playerCurrentIndex(void *player)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (!p)
    {
        return -1;
    }
    return p->currentIndex.load();
}
int Multimedia_Loader::playerPlaylistSize(void *player)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (!p)
    {
        return 0;
    }
    std::lock_guard<std::mutex> lock(p->playlistMutex);
    return p->playlist.size();
}
int Multimedia_Loader::playerPlaybackOption(void *player)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (!p)
    {
        return -1;
    }
    return p->playbackOption.load();
}
qint64 Multimedia_Loader::playerDuration(void *player)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (!p)
    {
        return 0;
    }

    qint64 measured = p->measuredDurationMs.loadRelaxed();
    if (measured > 0)
    {
        return measured;
    }

    if (!p->fmtCtx)
    {
        return 0;
    }

    unsigned int n = FfmpegABI::formatNbStreams(p->fmtCtx);
    int64_t bestUs = 0;

    AVRational usQ;
    usQ.num = 1;
    usQ.den = AV_TIME_BASE;

    auto *ff = Ffmpeg_Loader::instance();

    for (unsigned int i = 0; i < n; ++i)
    {
        void *st = FfmpegABI::formatStream(p->fmtCtx, static_cast<int>(i));
        if (!st)
        {
            continue;
        }

        int64_t d = FfmpegABI::streamDuration(st);
        if (d <= 0 || d == AV_NOPTS_VALUE)
        {
            continue;
        }

        AVRational tb = FfmpegABI::streamTimeBase(st);
        if (tb.num <= 0 || tb.den <= 0)
        {
            continue;
        }

        int64_t us = 0;
        if (ff->m_av_rescale_q)
        {
            us = ff->m_av_rescale_q(d, tb, usQ);
        }
        else
        {
            us = d * tb.num * AV_TIME_BASE / tb.den;
        }
        if (us > bestUs)
        {
            bestUs = us;
        }
    }

    if (bestUs <= 0)
    {
        int64_t dur = FfmpegABI::formatDuration(p->fmtCtx);
        if (dur > 0 && dur != AV_NOPTS_VALUE)
        {
            bestUs = dur;
        }
    }

    // 直播流：duration 为 0 或 AV_NOPTS_VALUE
    if (bestUs <= 0)
    {
        // 返回 0 表示时长未知
        // GUI 侧应据此禁用进度条或显示"直播"
        return 0;
    }

    qint64 calculatedMs = bestUs / 1000;
    qint64 seenMs = p->maxPositionSeen.loadRelaxed();
    return (seenMs > calculatedMs) ? seenMs : calculatedMs;
}
int Multimedia_Loader::playerState(void *player)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    return p ? p->state.load() : -1;
}
int Multimedia_Loader::playerMediaStatus(void *player)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    return p ? p->mediaStatus.load() : -1;
}
void Multimedia_Loader::playerSetVideoOutput(void *player, void *videoItem)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (!p)
    {
        return;
    }
    p->videoItem = static_cast<Ffmpeg_Video_Item *>(videoItem);
}
void Multimedia_Loader::playerClearMedia(void *player)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (!p)
    {
        return;
    }
    closePlayer(p);
    {
        std::lock_guard<std::mutex> lock(p->playlistMutex);
        p->playlist.clear();
        p->nextIndexController = nullptr;
    }
    p->currentIndex.store(0);
    p->mediaStatus = Multimedia_Loader::NoMedia;
    p->state = Multimedia_Loader::StoppedState;
    p->maxPositionSeen = 0;
    p->measuredDurationMs = 0;
    p->firstFrameDecoded = false;
    p->videoClockReset = true;
    p->restartSameEntryPending = false;
}
bool Multimedia_Loader::playerHasMedia(void *player)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (!p)
    {
        return false;
    }
    std::lock_guard<std::mutex> lock(p->playlistMutex);
    return !p->playlist.isEmpty() && p->mediaStatus.load() != Multimedia_Loader::NoMedia;
}
// ============================================================
// QGraphicsVideoItem 替代
// ============================================================
void *Multimedia_Loader::createVideoItem()
{
    return new Ffmpeg_Video_Item();
}
void Multimedia_Loader::destroyVideoItem(void *item)
{
    delete static_cast<Ffmpeg_Video_Item *>(item);
}
QSize Multimedia_Loader::videoItemSize(void *item)
{
    auto *v = static_cast<Ffmpeg_Video_Item *>(item);
    if (!v)
    {
        return QSize();
    }
    return v->nativeSize().toSize();
}
void Multimedia_Loader::videoItemSetSize(void *item, const QSizeF &size)
{
    auto *v = static_cast<Ffmpeg_Video_Item *>(item);
    if (!v)
    {
        return;
    }
    v->setSize(size);
}
void Multimedia_Loader::videoItemSetAspectRatioMode(void *item, Qt::AspectRatioMode mode)
{
    auto *v = static_cast<Ffmpeg_Video_Item *>(item);
    if (!v)
    {
        return;
    }
    v->setAspectRatioMode(mode);
}
// ============================================================
// QAudioDecoder 替代
// ============================================================
void *Multimedia_Loader::createAudioDecoder(QObject *parent)
{
    return new Ffmpeg_Audio_Decoder(parent);
}
void Multimedia_Loader::destroyAudioDecoder(void *decoder)
{
    auto *d = static_cast<Ffmpeg_Audio_Decoder *>(decoder);
    if (!d)
    {
        return;
    }
    d->abort = true;
    d->generation.fetchAndAddRelaxed(1);
    if (d->thread.joinable())
    {
        d->thread.join();
    }
    delete d;
}
void Multimedia_Loader::decoderSetSourceFilename(void *decoder, const QString &fileName)
{
    auto *d = static_cast<Ffmpeg_Audio_Decoder *>(decoder);
    if (!d)
    {
        return;
    }
    d->fileName = fileName;
}
void Multimedia_Loader::decoderStart(void *decoder)
{
    auto *d = static_cast<Ffmpeg_Audio_Decoder *>(decoder);
    if (!d)
    {
        return;
    }
    if (d->thread.joinable())
    {
        d->abort = true;
        d->generation.fetchAndAddRelaxed(1);
        d->thread.join();
    }
    d->abort = false;
    const uint64_t gen = d->generation.fetchAndAddRelaxed(1) + 1;
    d->thread = std::thread(&Multimedia_Loader::audioDecoderThreadFunc, d, gen);
}
void Multimedia_Loader::decoderStop(void *decoder)
{
    auto *d = static_cast<Ffmpeg_Audio_Decoder *>(decoder);
    if (!d)
    {
        return;
    }
    d->abort = true;
    d->generation.fetchAndAddRelaxed(1);
    if (d->thread.joinable())
    {
        d->thread.join();
    }
}
// ============================================================
// 回调设置
// ============================================================
void Multimedia_Loader::setPlayerPositionChangedCallback(void *player, std::function<void(qint64)> cb)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (p)
    {
        p->positionCb = cb;
    }
}
void Multimedia_Loader::setPlayerStateChangedCallback(void *player, std::function<void(int)> cb)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (p)
    {
        p->stateCb = cb;
    }
}
void Multimedia_Loader::setPlayerMediaStatusChangedCallback(void *player, std::function<void(int)> cb)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (p)
    {
        p->mediaStatusCb = cb;
    }
}
void Multimedia_Loader::setPlayerCurrentIndexChangedCallback(void *player, std::function<void(int)> cb)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (p)
    {
        p->currentIndexCb = cb;
    }
}
void Multimedia_Loader::setAudioDecoderBufferReadyCallback(void *decoder,
                                                           std::function<void(const QByteArray &, int, int, int, int)> cb)
{
    auto *d = static_cast<Ffmpeg_Audio_Decoder *>(decoder);
    if (d)
    {
        d->bufferReadyCb = cb;
    }
}
void Multimedia_Loader::setAudioDecoderFinishedCallback(void *decoder, std::function<void()> cb)
{
    auto *d = static_cast<Ffmpeg_Audio_Decoder *>(decoder);
    if (d)
    {
        d->finishedCb = cb;
    }
}
void Multimedia_Loader::setVideoItemNativeSizeChangedCallback(void *item, std::function<void(const QSizeF &)> cb)
{
    auto *v = static_cast<Ffmpeg_Video_Item *>(item);
    if (!v)
    {
        return;
    }
    QObject::connect(v, &Ffmpeg_Video_Item::nativeSizeChanged,
                     this,
                     [cb](const QSizeF &size)
    {
        if (cb)
        {
            cb(size);
        }
    });
}
void Multimedia_Loader::removePlayerPositionChangedCallback(void *player)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (p)
    {
        p->positionCb = nullptr;
    }
}
void Multimedia_Loader::removePlayerStateChangedCallback(void *player)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (p)
    {
        p->stateCb = nullptr;
    }
}
void Multimedia_Loader::removePlayerMediaStatusChangedCallback(void *player)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (p)
    {
        p->mediaStatusCb = nullptr;
    }
}
void Multimedia_Loader::removePlayerCurrentIndexChangedCallback(void *player)
{
    auto *p = static_cast<Ffmpeg_Player *>(player);
    if (p)
    {
        p->currentIndexCb = nullptr;
    }
}
void Multimedia_Loader::removeVideoItemNativeSizeChangedCallback(void *item)
{
    auto *v = static_cast<Ffmpeg_Video_Item *>(item);
    if (v)
    {
        QObject::disconnect(v, &Ffmpeg_Video_Item::nativeSizeChanged, this, nullptr);
    }
}
void Multimedia_Loader::removeAudioDecoderBufferReadyCallback(void *decoder)
{
    auto *d = static_cast<Ffmpeg_Audio_Decoder *>(decoder);
    if (d)
    {
        d->bufferReadyCb = nullptr;
    }
}
void Multimedia_Loader::removeAudioDecoderFinishedCallback(void *decoder)
{
    auto *d = static_cast<Ffmpeg_Audio_Decoder *>(decoder);
    if (d)
    {
        d->finishedCb = nullptr;
    }
}
