#ifndef MUSICPLAYER_H
#define MUSICPLAYER_H

#include <QObject>
#include <QUrl>
#include <QList>
#include <functional>

class Multimedia_Loader_Interface;

// QMediaPlayer 替代。
// 只依赖 Multimedia_Loader_Interface，不依赖具体 Multimedia_Loader 类。
// 宿主 Easy_Desktop 0.0.3+ 提供 loader 时 attach 宿主 loader，
// 否则 fallback 到 Multimedia_Loader::instance()。
// State / MediaStatus 数值与 QMediaPlayer 一致，原 switch 只改枚举名。
class MusicPlayer : public QObject
{
    Q_OBJECT
public:
    enum State
    {
        StoppedState = 0,
        PlayingState = 1,
        PausedState = 2
    };
    enum MediaStatus
    {
        UnknownMediaStatus = 0,
        NoMedia = 1,
        LoadingMedia = 2,
        LoadedMedia = 3,
        StalledMedia = 4,
        BufferingMedia = 5,
        BufferedMedia = 6,
        EndOfMedia = 7,
        InvalidMedia = 8
    };

    explicit MusicPlayer(QObject *parent = nullptr);
    ~MusicPlayer() override;

    // loader 注入。幂等：同 loader 不重建 player。
    // 每次 attach 会重新注册 4 个回调（state / position / mediaStatus / currentIndex）。
    void attachLoader(Multimedia_Loader_Interface *loader);
    void detachLoader();
    bool isAttached() const;

    // true = 宿主提供 loader；false = 自己 fallback 到 Multimedia_Loader::instance()
    bool isHosted() const;
    Multimedia_Loader_Interface *loader() const;

    void setMedia(const QUrl &url);
    void setPlaylist(const QList<QUrl> &urls, int startIndex = 0);
    void play();
    void pause();
    void stop();
    void setPosition(qint64 pos);
    void setVolume(int volume);
    void setPlaybackRate(qreal rate);
    void setPitch(qreal pitch);
    void setPlaybackOption(int option);
    void setNextIndexController(std::function<int(int)> ctrl);
    void clearMedia();
    bool hasMedia() const;

    int currentIndex() const;
    int playlistSize() const;
    int playbackOption() const;
    qint64 position() const;
    qint64 duration() const;
    State state() const;
    MediaStatus mediaStatus() const;
    bool isFinished() const;
    int volume() const;
    qreal playbackRate() const;
    qreal pitch() const;

signals:
    void stateChanged(int state);
    void positionChanged(qint64 pos);
    void mediaStatusChanged(int status);
    void currentIndexChanged(int index);
    void errorOccurred(const QString &msg);

private:
    void connectCallbacks();
    void disconnectCallbacks();

    Multimedia_Loader_Interface *m_loader = nullptr;
    void *m_player = nullptr;
    bool m_hosted = false;
    qint64 m_cachedPosition = 0;
    int m_cachedVolume = 100;
    qreal m_cachedRate = 1.0;
    qreal m_cachedPitch = 1.0;
};

#endif
