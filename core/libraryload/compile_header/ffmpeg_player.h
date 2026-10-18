#ifndef FFMPEG_PLAYER_H
#define FFMPEG_PLAYER_H

#include <QObject>
#include <QString>
#include <QUrl>
#include <QList>
#include <QAtomicInteger>
#include <functional>
#include <atomic>

// [patch:32bit_atomic_cache_pro]
// 32 位平台下 std::atomic<qint64> 可能依赖 libatomic;
// 改用 QAtomicInteger, 让 Qt 内联 cmpxchg8b / ldrexd 序列。
// 仅 8 字节原子类型改写; bool/int/qreal 保持 std::atomic。
#include <thread>
#include <mutex>
#include <chrono>
#include <cstring>

#include "ffmpeg_internal_types.h"
#include "ffmpeg_video_item.h"

struct pa_simple;

// [patch:no_libatomic]
// std::atomic<qreal> 在 i386 / arm32 上可能生成对 __atomic_* 的调用, 需要链接 -latomic。
// 用 QAtomicInteger<quint64> 存 IEEE754 位模式, Qt 保证编译期内联 8 字节原子指令。
// 接口与 std::atomic<qreal> 兼容: load() / loadRelaxed() / store() / storeRelaxed() /
//                                    operator= / operator qreal()
class AtomicQReal
{
public:
    AtomicQReal() = default;
    AtomicQReal(qreal v) { storeRelaxed(v); }

    AtomicQReal &operator=(qreal v) { storeRelaxed(v); return *this; }
    operator qreal() const { return loadRelaxed(); }

    qreal load() const { return loadRelaxed(); }
    qreal load(std::memory_order) const { return loadRelaxed(); }
    qreal loadRelaxed() const
    {
        quint64 bits = m_bits.loadRelaxed();
        qreal v;
        std::memcpy(&v, &bits, sizeof(v));
        return v;
    }
    qreal loadAcquire() const
    {
        quint64 bits = m_bits.loadAcquire();
        qreal v;
        std::memcpy(&v, &bits, sizeof(v));
        return v;
    }

    void store(qreal v) { storeRelaxed(v); }
    void store(qreal v, std::memory_order) { storeRelaxed(v); }
    void storeRelaxed(qreal v)
    {
        quint64 bits;
        std::memcpy(&bits, &v, sizeof(bits));
        m_bits.storeRelaxed(bits);
    }
    void storeRelease(qreal v)
    {
        quint64 bits;
        std::memcpy(&bits, &v, sizeof(bits));
        m_bits.storeRelease(bits);
    }

private:
    QAtomicInteger<quint64> m_bits{0x3FF0000000000000ULL};  // 1.0 的 IEEE754 位模式
};

typedef struct _snd_pcm snd_pcm_t;

enum class Ffmpeg_Audio_Backend
{
    None,
    Pulse,
    Alsa
};

class Ffmpeg_Player
{
public:
    enum State
    {
        StoppedState = 0,
        PlayingState = 1,
        PausedState  = 2
    };
    enum MediaStatus
    {
        UnknownMediaStatus = 0,
        NoMedia            = 1,
        LoadingMedia       = 2,
        LoadedMedia        = 3,
        StalledMedia       = 4,
        BufferingMedia     = 5,
        BufferedMedia      = 6,
        EndOfMedia         = 7,
        InvalidMedia       = 8
    };

    QObject *parent = nullptr;

    // ============================================================
    // 播放列表（由 playlistMutex 保护；解码线程运行期间不改动）
    //   playbackOption 含义：
    //     0 = 播完暂停
    //     1 = 播完播放列表下一项（到列表尽头停止）
    //     2 = 播完播放列表下一项（到列表尽头回到列表开头）
    //     3 = 单曲循环
    //     4 = 使用 nextIndexController 控制，传入当前 index，返回目标 index；
    //         返回值超出 [0, size-1] 会被自动钳制
    // ============================================================
    std::mutex playlistMutex;
    QList<QUrl> playlist;
    std::atomic<int> currentIndex{0};
    std::atomic<int> playbackOption{0};
    std::function<int(int)> nextIndexController;

    // 所有 FFmpeg 上下文都用 void *, 因Ffmpeg_Loader 的接口跨 ABI
    void *fmtCtx = nullptr;
    void *videoCtx = nullptr;
    void *audioCtx = nullptr;
    int videoStream = -1;
    int audioStream = -1;

    void *audioCodec = nullptr;

    std::thread decodeThread;
    std::atomic<bool> abort{false};
    std::atomic<bool> paused{false};
    std::atomic<int> state{StoppedState};
    std::atomic<int> mediaStatus{NoMedia};
    QAtomicInteger<qint64> position{0};
    std::atomic<int> volume{100};
    AtomicQReal playbackRate{1.0};
    AtomicQReal pitch{1.0};

    Ffmpeg_Video_Item *videoItem = nullptr;

    Ffmpeg_Audio_Backend backend = Ffmpeg_Audio_Backend::None;
    pa_simple *pulseSimple = nullptr;
    snd_pcm_t *alsaPcm = nullptr;
    int audioSampleRate = 44100;
    int audioChannels = 2;
    QAtomicInteger<qint64> audioClock{0};

    // avfilter 上下文全部 void *，只在 decode 线程访问
    void *filterGraph = nullptr;
    void *srcCtx = nullptr;
    void *sinkCtx = nullptr;
    std::mutex filterMutex;

    // rebuild 请求：GUI 线程置 true，decode 线程消费
    std::atomic<bool> filterRebuildRequested{false};
    std::chrono::steady_clock::time_point lastRebuildTime;

    // rebuild 需要的源参数（建图时保存，rebuild 直接复用）
    int inSampleRate = 44100;
    int inChannels = 2;
    int abufferFmt = 8;   // AV_SAMPLE_FMT_FLTP
    int inChannelLayout = 0;

    std::atomic<bool> seekRequested{false};
    QAtomicInteger<qint64> seekTargetMs{0};
    std::atomic<bool> restartSameEntryPending{false};

    std::atomic<bool> firstFrameDecoded{false};
    std::atomic<bool> videoClockReset{true};

    QAtomicInteger<qint64> maxPositionSeen{0};
    QAtomicInteger<qint64> measuredDurationMs{0};
    std::chrono::steady_clock::time_point lastPositionCbTime;

    std::function<void(qint64)> positionCb;
    std::function<void(int)> stateCb;
    std::function<void(int)> mediaStatusCb;
    std::function<void(int)> currentIndexCb;

    std::atomic<int> retryCount{0};
    static constexpr int kMaxRetries = 10;
    static constexpr int kRetryDelaySec = 5;
};

#endif // FFMPEG_PLAYER_H
