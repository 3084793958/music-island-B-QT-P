#include "musicplayer.h"
#include "core/libraryload/multimedia_loader.h"
#include "interfaces/loader/multimedia_loader_interface.h"
#include <QPointer>

MusicPlayer::MusicPlayer(QObject *parent)
    : QObject(parent)
{}
MusicPlayer::~MusicPlayer()
{
    disconnectCallbacks();
    if (m_loader && m_player)
    {
        m_loader->destroyMediaPlayer(m_player);
        m_player = nullptr;
    }
    m_loader = nullptr;
}
void MusicPlayer::attachLoader(Multimedia_Loader_Interface *loader)
{
    if (!loader)
    {
        emit errorOccurred(QStringLiteral("loader 为空"));
        return;
    }
    if (m_loader == loader && m_player)
    {
        return;
    }
    if (m_loader && m_player)
    {
        disconnectCallbacks();
        m_loader->destroyMediaPlayer(m_player);
        m_player = nullptr;
    }
    m_loader = loader;
    m_hosted = (loader != Multimedia_Loader::instance());
    if (!m_loader->isLoaded())
    {
        emit errorOccurred(QStringLiteral("Multimedia loader 加载失败"));
        m_loader = nullptr;
        return;
    }
    m_player = m_loader->createMediaPlayer(this);
    if (!m_player)
    {
        emit errorOccurred(QStringLiteral("createMediaPlayer 返回 nullptr"));
        m_loader = nullptr;
        return;
    }
    connectCallbacks();
}
void MusicPlayer::detachLoader()
{
    if (m_loader && m_player)
    {
        disconnectCallbacks();
        m_loader->destroyMediaPlayer(m_player);
        m_player = nullptr;
    }
    m_loader = nullptr;
    m_hosted = false;
}
bool MusicPlayer::isAttached() const
{
    return m_loader != nullptr && m_player != nullptr;
}
bool MusicPlayer::isHosted() const
{
    return m_hosted;
}
Multimedia_Loader_Interface *MusicPlayer::loader() const
{
    return m_loader;
}
void MusicPlayer::connectCallbacks()
{
    if (!m_loader || !m_player)
    {
        return;
    }
    QPointer<MusicPlayer> safeThis(this);
    
    m_loader->setPlayerStateChangedCallback(m_player, [safeThis](int s)
    {
        if (!safeThis) return;
        emit safeThis->stateChanged(s);
    });
    m_loader->setPlayerPositionChangedCallback(m_player, [safeThis](qint64 p)
    {
        if (!safeThis) return;
        safeThis->m_cachedPosition = p;
        emit safeThis->positionChanged(p);
    });
    m_loader->setPlayerMediaStatusChangedCallback(m_player, [safeThis](int s)
    {
        if (!safeThis) return;
        emit safeThis->mediaStatusChanged(s);
        if (s == static_cast<int>(InvalidMedia))
        {
            emit safeThis->errorOccurred(QStringLiteral("媒体无效或解码失败"));
        }
    });
    m_loader->setPlayerCurrentIndexChangedCallback(m_player, [safeThis](int i)
    {
        if (!safeThis) return;
        emit safeThis->currentIndexChanged(i);
    });
}
void MusicPlayer::disconnectCallbacks()
{
    if (!m_loader || !m_player)
    {
        return;
    }
    m_loader->removePlayerStateChangedCallback(m_player);
    m_loader->removePlayerPositionChangedCallback(m_player);
    m_loader->removePlayerMediaStatusChangedCallback(m_player);
    m_loader->removePlayerCurrentIndexChangedCallback(m_player);
}
void MusicPlayer::setMedia(const QUrl &url)
{
    if (!m_loader || !m_player)
    {
        return;
    }
    m_loader->playerSetMedia(m_player, url);
}
void MusicPlayer::setPlaylist(const QList<QUrl> &urls, int startIndex)
{
    if (!m_loader || !m_player)
    {
        return;
    }
    m_loader->playerSetPlaylist(m_player, urls, startIndex);
}
void MusicPlayer::play()
{
    if (!m_loader || !m_player)
    {
        return;
    }
    m_loader->playerPlay(m_player);
}
void MusicPlayer::pause()
{
    if (!m_loader || !m_player)
    {
        return;
    }
    m_loader->playerPause(m_player);
}
void MusicPlayer::stop()
{
    if (!m_loader || !m_player)
    {
        return;
    }
    m_loader->playerStop(m_player);
}
void MusicPlayer::setPosition(qint64 pos)
{
    if (!m_loader || !m_player)
    {
        return;
    }
    m_cachedPosition = pos;
    m_loader->playerSetPosition(m_player, pos);
}
void MusicPlayer::setVolume(int volume)
{
    if (!m_loader || !m_player)
    {
        return;
    }
    m_cachedVolume = qBound(0, volume, 300);
    m_loader->playerSetVolume(m_player, m_cachedVolume);
}
void MusicPlayer::setPlaybackRate(qreal rate)
{
    if (!m_loader || !m_player)
    {
        return;
    }
    m_cachedRate = qBound(0.25, rate, 4.0);
    m_loader->playerSetPlaybackRate(m_player, m_cachedRate);
}
void MusicPlayer::setPitch(qreal pitch)
{
    if (!m_loader || !m_player)
    {
        return;
    }
    m_cachedPitch = qBound(0.5, pitch, 2.0);
    m_loader->playerSetPitch(m_player, m_cachedPitch);
}
void MusicPlayer::setPlaybackOption(int option)
{
    if (!m_loader || !m_player)
    {
        return;
    }
    m_loader->playerSetPlaybackOption(m_player, option);
}
void MusicPlayer::setNextIndexController(std::function<int(int)> ctrl)
{
    if (!m_loader || !m_player)
    {
        return;
    }
    m_loader->playerSetNextIndexController(m_player, std::move(ctrl));
}
void MusicPlayer::clearMedia()
{
    if (!m_loader || !m_player)
    {
        return;
    }
    m_loader->playerClearMedia(m_player);
}
bool MusicPlayer::hasMedia() const
{
    if (!m_loader || !m_player)
    {
        return false;
    }
    return m_loader->playerHasMedia(m_player);
}
int MusicPlayer::currentIndex() const
{
    if (!m_loader || !m_player)
    {
        return -1;
    }
    return m_loader->playerCurrentIndex(m_player);
}
int MusicPlayer::playlistSize() const
{
    if (!m_loader || !m_player)
    {
        return 0;
    }
    return m_loader->playerPlaylistSize(m_player);
}
int MusicPlayer::playbackOption() const
{
    if (!m_loader || !m_player)
    {
        return -1;
    }
    return m_loader->playerPlaybackOption(m_player);
}
qint64 MusicPlayer::position() const
{
    return m_cachedPosition;
}
qint64 MusicPlayer::duration() const
{
    if (!m_loader || !m_player)
    {
        return 0;
    }
    return m_loader->playerDuration(m_player);
}
MusicPlayer::State MusicPlayer::state() const
{
    if (!m_loader || !m_player)
    {
        return StoppedState;
    }
    return static_cast<State>(m_loader->playerState(m_player));
}
MusicPlayer::MediaStatus MusicPlayer::mediaStatus() const
{
    if (!m_loader || !m_player)
    {
        return NoMedia;
    }
    return static_cast<MediaStatus>(m_loader->playerMediaStatus(m_player));
}
bool MusicPlayer::isFinished() const
{
    return state() == PausedState && mediaStatus() == EndOfMedia;
}
int MusicPlayer::volume() const
{
    return m_cachedVolume;
}
qreal MusicPlayer::playbackRate() const
{
    return m_cachedRate;
}
qreal MusicPlayer::pitch() const
{
    return m_cachedPitch;
}
