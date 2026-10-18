#ifndef MULTIMEDIA_LOADER_H
#define MULTIMEDIA_LOADER_H

#include <QObject>
#include <QUrl>
#include <QList>
#include <QString>
#include <QByteArray>
#include <QImage>
#include <QSizeF>
#include <functional>
#include <atomic>
#include <mutex>

#include "compile_header/ffmpeg_video_item.h"

#include "interfaces/loader/multimedia_loader_interface.h"

class Ffmpeg_Player;
class Ffmpeg_Audio_Decoder;

class Multimedia_Loader : public QObject, public Multimedia_Loader_Interface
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

    static Multimedia_Loader *instance();
    static void cleanup();
    Multimedia_Loader(const Multimedia_Loader &) = delete;
    Multimedia_Loader &operator=(const Multimedia_Loader &) = delete;

    int loadLibrary(bool force = false) override;
    bool isLoaded() const override;
    P_Version loader_version() override;

    void *createMediaPlayer(QObject *parent = nullptr) override;
    void destroyMediaPlayer(void *player) override;

    void playerSetMedia(void *player, const QUrl &url) override;
    void playerSetPlaylist(void *player, const QList<QUrl> &urls, int startIndex = 0) override;

    void playerPlay(void *player) override;
    void playerPause(void *player) override;
    void playerStop(void *player) override;
    void playerSetPosition(void *player, qint64 pos) override;
    void playerSetVolume(void *player, int volume) override;
    void playerSetPlaybackRate(void *player, qreal rate) override;
    void playerSetPitch(void *player, qreal pitch) override;


    void playerSetPlaybackOption(void *player, int option) override;
    void playerSetNextIndexController(void *player, std::function<int(int)> controller) override;

    int playerCurrentIndex(void *player) override;
    int playerPlaylistSize(void *player) override;
    int playerPlaybackOption(void *player) override;

    qint64 playerDuration(void *player) override;
    int playerState(void *player) override;
    int playerMediaStatus(void *player) override;
    void playerSetVideoOutput(void *player, void *videoItem) override;
    void playerClearMedia(void *player) override;
    bool playerHasMedia(void *player) override;

    void *createVideoItem() override;
    void destroyVideoItem(void *item) override;
    QSize videoItemSize(void *item) override;
    void videoItemSetSize(void *item, const QSizeF &size) override;
    void videoItemSetAspectRatioMode(void *item, Qt::AspectRatioMode mode) override;

    void *createAudioDecoder(QObject *parent = nullptr) override;
    void destroyAudioDecoder(void *decoder) override;
    void decoderSetSourceFilename(void *decoder, const QString &fileName) override;
    void decoderStart(void *decoder) override;
    void decoderStop(void *decoder) override;

    void setPlayerPositionChangedCallback(void *player, std::function<void(qint64)> cb) override;
    void setPlayerStateChangedCallback(void *player, std::function<void(int)> cb) override;
    void setPlayerMediaStatusChangedCallback(void *player, std::function<void(int)> cb) override;
    void setPlayerCurrentIndexChangedCallback(void *player, std::function<void(int)> cb) override;
    void setAudioDecoderBufferReadyCallback(void *decoder, std::function<void(const QByteArray &, int, int, int, int)> cb) override;
    void setAudioDecoderFinishedCallback(void *decoder, std::function<void()> cb) override;
    void setVideoItemNativeSizeChangedCallback(void *item, std::function<void(const QSizeF &)> cb) override;

    void removePlayerPositionChangedCallback(void *player) override;
    void removePlayerStateChangedCallback(void *player) override;
    void removePlayerMediaStatusChangedCallback(void *player) override;
    void removePlayerCurrentIndexChangedCallback(void *player) override;
    void removeVideoItemNativeSizeChangedCallback(void *item) override;
    void removeAudioDecoderBufferReadyCallback(void *decoder) override;
    void removeAudioDecoderFinishedCallback(void *decoder) override;

private:
    explicit Multimedia_Loader(QObject *parent = nullptr);
    ~Multimedia_Loader() override;

    static bool applyCodecparToContext(void *avctx, void *par);
    static bool buildAudioFilterGraph(Ffmpeg_Player *p, int inSampleRate, int inChannels, int abufferFmt);
    static void freeAudioFilterGraph(Ffmpeg_Player *p);
    static void fillMeasuredDuration(Ffmpeg_Player *p, void *fmt);
    static void cleanupCurrentEntry(Ffmpeg_Player *p);
    static void closePlayer(Ffmpeg_Player *p);
    static void decodeThreadFunc(Ffmpeg_Player *p);
    static void audioDecoderThreadFunc(Ffmpeg_Audio_Decoder *d, uint64_t gen);

    static std::atomic<Multimedia_Loader *> m_instance;
    static std::mutex m_mutex;
};

#endif // MULTIMEDIA_LOADER_H
