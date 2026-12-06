#include "showkeyplugin.h"
#include "musicisland_loader_dialog.h"
#include "trans_settings_dialog.h"
#include "core/libraryload/global_loader.h"
#include "core/libraryload/multimedia_loader.h"
#include "core/libraryload/qnetwork_loader.h"
#include "core/libraryload/qdbus_loader.h"
#include "interfaces/loader/multimedia_loader_interface.h"
#include "interfaces/loader/qnetwork_loader_interface.h"
#include "interfaces/loader/qdbus_loader_interface.h"
#include "core/tools/trans/trans_sender.h"
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QFileDialog>
#include <QFontDialog>
#include <QColorDialog>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSettings>
#include <QApplication>
#include <QVBoxLayout>
#include <cmath>
#include <fstream>
#include <algorithm>
#include "core/tools/secure_settings/securesettings.h"
#include "core/tools/command/my_linux_libs.h"

QString ShowKeyPlugin::open_file_location_command = "dde-file-manager --show-item %F";

ShowKeyPlugin::ShowKeyPlugin(QObject *parent)
    : QObject(parent)
{
    font = QApplication::font();
    lyric_font = QApplication::font();
}
ShowKeyPlugin::~ShowKeyPlugin()
{
    update_timer->stop();
    to_do_timer->stop();
    
    if (play_main)
    {
        play_main->disconnect(this);
        play_main->stop();
        play_main->detachLoader();
        delete play_main;
        play_main = nullptr;
    }
    if (m_tryPlayer)
    {
        m_tryPlayer->disconnect(this);
        m_tryPlayer->stop();
        m_tryPlayer->detachLoader();
        delete m_tryPlayer;
        m_tryPlayer = nullptr;
    }
    
    if (m_fadeAnim)
    {
        m_fadeAnim->stop();
        delete m_fadeAnim;
        m_fadeAnim = nullptr;
    }
    if (m_pluginWidget)
    {
        delete m_pluginWidget;
        m_pluginWidget = nullptr;
    }
    if (m_tipsWidget)
    {
        delete m_tipsWidget;
        m_tipsWidget = nullptr;
    }
    if (m_popupWidget)
    {
        delete m_popupWidget;
        m_popupWidget = nullptr;
    }
}
const QString ShowKeyPlugin::pluginName() const
{
    return QStringLiteral("Music_island");
}
const QString ShowKeyPlugin::pluginDisplayName() const
{
    return QStringLiteral("Music island");
}
void ShowKeyPlugin::init(PluginProxyInterface *proxyInter)
{
    m_proxyInter = proxyInter;
    m_pluginWidget = new InformationWidget;
    m_tipsWidget = new QLabel;
    m_popupWidget = new InformationPopup;
    play_main = new MusicPlayer(this);
    m_tryPlayer = new MusicPlayer(this);
    connectMusicPlayerSignals();
    connectUiSignals();
    if (!pluginIsDisable())
    {
        if (m_proxyInter)
        {
            m_proxyInter->itemAdded(this, pluginName());
        }
    }
    load();
    QTimer::singleShot(0, this, [this]()
    {
        if (!m_loaderAttached)
        {
            loadLoaderPathsFromSettings();
            Multimedia_Loader_Interface *mm = Multimedia_Loader::instance();
            play_main->attachLoader(mm);
            if (m_tryPlayer)
            {
                m_tryPlayer->attachLoader(mm);
            }
            m_loaderAttached = true;
        }
        if (!m_netLoader)
        {
            m_netLoader = QNetwork_Loader::instance();
        }
        if (!m_dbusLoader)
        {
            m_dbusLoader = QDbus_Loader::instance();
            m_dbusEnabled = m_dbusLoader->isLoaded();
        }
        if (m_pluginWidget && m_pluginWidget->getting_music_widget)
        {
            m_pluginWidget->getting_music_widget->attachLoaders(m_netLoader, m_tryPlayer);
        }
        applyLoadedData();
    });
    update_timer->setInterval(50);
    connect(update_timer, &QTimer::timeout, this, &ShowKeyPlugin::timer_update);
    connect(to_do_timer, &QTimer::timeout, this, &ShowKeyPlugin::timer_to_do);
}
void ShowKeyPlugin::init_V_0_0_3(const QStringList &loaderNames,
                                  const P_Sender *seek_loader_sender,
                                  const P_Sender *recive_loader_sender)
{
    Q_UNUSED(loaderNames);
    if (!seek_loader_sender || !recive_loader_sender)
    {
        return;
    }
    auto request = [&](const QString &name) -> void *
    {
        void *result = nullptr;
        auto conn = QObject::connect(
            const_cast<P_Sender *>(recive_loader_sender),
            &P_Sender::sig_Send_Ptr,
            this,
            [&result](void *p)
            {
                result = p;
            },
            Qt::DirectConnection);
        const_cast<P_Sender *>(seek_loader_sender)->Send_Data(name);
        QObject::disconnect(conn);
        return result;
    };
    auto *mm = static_cast<Multimedia_Loader_Interface *>(request(QStringLiteral("Multimedia_Loader")));
    auto *net = static_cast<QNetwork_Loader_Interface *>(request(QStringLiteral("QNetwork_Loader")));
    auto *db = static_cast<QDbus_Loader_Interface *>(request(QStringLiteral("Dbus_Loader")));
    Multimedia_Loader_Interface *useMm = mm ? mm : Multimedia_Loader::instance();
    if (play_main)
    {
        play_main->attachLoader(useMm);
    }
    if (m_tryPlayer)
    {
        m_tryPlayer->attachLoader(useMm);
    }
    m_hostNetwork = net;
    m_netLoader = net ? net : QNetwork_Loader::instance();
    m_hostDbus = db;
    m_dbusLoader = db ? db : QDbus_Loader::instance();
    m_dbusEnabled = m_dbusLoader->isLoaded();
    if (m_pluginWidget && m_pluginWidget->getting_music_widget)
    {
        m_pluginWidget->getting_music_widget->attachLoaders(m_netLoader, m_tryPlayer);
    }
    m_loaderAttached = true;
}
void ShowKeyPlugin::Trans_Update()
{
    Trans_Sender::Trans_All();
}
void ShowKeyPlugin::call_plugin_save()
{
    if (!m_pluginWidget || !m_popupWidget)
    {
        return;
    }
    save();
}
QWidget *ShowKeyPlugin::itemWidget(const QString &itemKey)
{
    Q_UNUSED(itemKey);
    return m_pluginWidget;
}
QWidget *ShowKeyPlugin::itemTipsWidget(const QString &itemKey)
{
    Q_UNUSED(itemKey);
    if (!m_pluginWidget || !m_popupWidget || !m_tipsWidget)
    {
        return m_tipsWidget;
    }
    if (!m_pluginWidget->already_start)
    {
        m_tipsWidget->setText(QStringLiteral("music island"));
    }
    else
    {
        m_tipsWidget->setText(QStringLiteral("正在播放:") + m_popupWidget->now_music_name);
    }
    return m_tipsWidget;
}
QWidget *ShowKeyPlugin::itemPopupApplet(const QString &itemKey)
{
    Q_UNUSED(itemKey);
    if (!m_pluginWidget || !m_popupWidget)
    {
        return nullptr;
    }

    if (!m_pluginWidget->can_popup && !m_update_sender)
    {
        if (m_update_sender)
        {
            m_update_sender->Send();
        }
        return nullptr;
    }

    m_popupWidget->size_x_this = 675;
    m_popupWidget->setMinimumSize(675, 350);
    m_popupWidget->resize(675, 350);

    if (m_update_sender)
    {
        m_update_sender->Send();
    }

    return m_popupWidget;
}
bool ShowKeyPlugin::pluginIsAllowDisable()
{
    return true;
}
bool ShowKeyPlugin::pluginIsDisable()
{
    if (m_proxyInter)
    {
        return m_proxyInter->getValue(this, "disabled", false).toBool();
    }
    return false;
}
void ShowKeyPlugin::pluginStateSwitched()
{
    const bool disabledNew = !pluginIsDisable();
    if (disabledNew)
    {
        disable_plugin();
    }
    if (m_proxyInter)
    {
        m_proxyInter->saveValue(this, "disabled", disabledNew);
    }
    if (disabledNew)
    {
        if (m_proxyInter)
        {
            m_proxyInter->itemRemoved(this, pluginName());
        }
    }
    else
    {
        if (m_proxyInter)
        {
            m_proxyInter->itemAdded(this, pluginName());
        }
    }
}
bool ShowKeyPlugin::pluginIsAllowUnload()
{
    return true;
}
void ShowKeyPlugin::pluginUnload()
{
    disable_plugin();
    update_timer->stop();
    to_do_timer->stop();
    if (m_fadeAnim)
    {
        m_fadeAnim->stop();
    }
    // 断开外界指针，防止宿主后续调用
    if (m_pluginWidget) m_pluginWidget->menu_sender = nullptr;
    if (m_popupWidget) m_popupWidget->menu_sender = nullptr;
    if (m_update_sender) m_update_sender = nullptr;
}
void ShowKeyPlugin::pluginGetCarrierQMenu(Carrier_Type carrier_type, QMenu *menu, P_Sender * const action_sender)
{
    if (carrier_type == PluginsItemInterface::Carrier_Type::Plugin_Item)
    {
        if (m_pluginWidget)
        {
            m_pluginWidget->set_carrier_menu(menu, action_sender);
        }
    }
    else if (carrier_type == PluginsItemInterface::Carrier_Type::Plugin_Popup)
    {
        if (m_popupWidget)
        {
            m_popupWidget->set_carrier_menu(menu, action_sender);
        }
    }
}
QSize ShowKeyPlugin::pluginSetWidgetSize(Carrier_Type carrier_type, bool *isValid)
{
    switch (carrier_type)
    {
        case PluginsItemInterface::Carrier_Type::Unknown:
        {
            *isValid = false;
            return QSize();
        }
        case PluginsItemInterface::Carrier_Type::Plugin_Item:
        {
            *isValid = true;
            return QSize();
        }
        case PluginsItemInterface::Carrier_Type::Plugin_Tips:
        {
            *isValid = true;
            return QSize();
        }
        case PluginsItemInterface::Carrier_Type::Plugin_Popup:
        {
            *isValid = true;
            return QSize(675, 350);
        }
    }
    *isValid = false;
    return QSize();
}
void ShowKeyPlugin::pluginGetIsMouseInPluginCarrier(Carrier_Type carrier_type, bool result)
{
    if (carrier_type == PluginsItemInterface::Carrier_Type::Plugin_Item)
    {
        if (m_pluginWidget)
        {
            m_pluginWidget->getIsMouseInPluginCarrier(result);
        }
    }
}
void ShowKeyPlugin::pluginGetSender(P_Sender * const update_sender, P_Sender * const send_data_sender)
{
    Q_UNUSED(send_data_sender);
    m_update_sender = update_sender;
}
bool ShowKeyPlugin::pluginSetShowCarrierCloseButton(Carrier_Type carrier_type, bool *isValid)
{
    if (carrier_type == PluginsItemInterface::Carrier_Type::Plugin_Tips
        || carrier_type == PluginsItemInterface::Carrier_Type::Plugin_Popup)
    {
        *isValid = true;
    }
    else
    {
        *isValid = false;
    }
    return false;
}
void ShowKeyPlugin::connectMusicPlayerSignals()
{
    connect(play_main, &MusicPlayer::positionChanged, this, &ShowKeyPlugin::onPositionChanged);
    connect(play_main, &MusicPlayer::stateChanged, this, &ShowKeyPlugin::onStateChanged);
    connect(play_main, &MusicPlayer::errorOccurred, this, &ShowKeyPlugin::onPlayerError);
    connect(m_tryPlayer, &MusicPlayer::errorOccurred, this, &ShowKeyPlugin::onPlayerError);
}
void ShowKeyPlugin::connectUiSignals()
{
    connect(m_pluginWidget, &InformationWidget::backClicked, this, &ShowKeyPlugin::onBackClicked);
    connect(m_pluginWidget, &InformationWidget::nextClicked, this, &ShowKeyPlugin::onNextClicked);
    connect(m_pluginWidget, &InformationWidget::playPauseClicked, this, &ShowKeyPlugin::onPlayPauseClicked);
    connect(m_pluginWidget, &InformationWidget::layoutChanged, this, &ShowKeyPlugin::onLayoutChanged);
    connect(m_pluginWidget, &InformationWidget::playlistChanged, this, &ShowKeyPlugin::onPlaylistChanged);
    connect(m_pluginWidget, &InformationWidget::save, this, [this]() { save(); });
    connect(m_pluginWidget, &InformationWidget::load, this, [this]()
    {
        load();
        applyLoadedData();
        m_pluginWidget->already_start = false;
    });
    connect(m_pluginWidget, &InformationWidget::font_setting, this, [this]() { font_setting(); });
    connect(m_pluginWidget, &InformationWidget::color_setting, this, [this]() { color_setting(); });
    connect(m_popupWidget, &InformationPopup::seekRequested, this, &ShowKeyPlugin::onSeekRequested);
    connect(m_popupWidget, &InformationPopup::volumeChanged, this, &ShowKeyPlugin::onVolumeChanged);
    connect(m_popupWidget, &InformationPopup::speedChanged, this, &ShowKeyPlugin::onSpeedChanged);
    connect(m_popupWidget, &InformationPopup::pitchChanged, this, &ShowKeyPlugin::onPitchChanged);
    connect(m_popupWidget, &InformationPopup::searchRequested, this, &ShowKeyPlugin::onSearchRequested);
    connect(m_popupWidget, &InformationPopup::trackDoubleClicked, this, &ShowKeyPlugin::onTrackDoubleClicked);
    connect(m_popupWidget, &InformationPopup::cleanAllRequested, this, &ShowKeyPlugin::onCleanAllRequested);
    connect(m_popupWidget, &InformationPopup::removeTrackRequested, this, &ShowKeyPlugin::onRemoveTrackRequested);
    connect(m_popupWidget, &InformationPopup::deleteFileRequested, this, &ShowKeyPlugin::onDeleteFileRequested);
    connect(m_popupWidget, &InformationPopup::openFileLocationRequested, this, &ShowKeyPlugin::onOpenFileLocationRequested);
    connect(m_popupWidget, &InformationPopup::openLocationSettingRequested, this, &ShowKeyPlugin::onOpenFileLocationSettingRequested);
    connect(m_popupWidget, &InformationPopup::transSettingRequested, this, [this]()
    {
        if (play_main->isHosted())
        {
            QMessageBox::information(nullptr, tr("提示"),
                tr("当前由 Easy_Desktop 提供翻译设置，\n请在 Easy_Desktop 的翻译设置中修改。"));
            return;
        }
        Trans_Settings_Dialog::showDialog(nullptr);
    });
    connect(m_popupWidget, &InformationPopup::moveUpRequested, this, &ShowKeyPlugin::onMoveUpRequested);
    connect(m_popupWidget, &InformationPopup::moveDownRequested, this, &ShowKeyPlugin::onMoveDownRequested);
    connect(m_popupWidget, &InformationPopup::waitToDoRequested, this, &ShowKeyPlugin::onWaitToDoRequested);
    connect(m_popupWidget, &InformationPopup::lyricModeChanged, this, &ShowKeyPlugin::onLyricModeChanged);
    connect(m_popupWidget, &InformationPopup::setLyricFontRequested, this, &ShowKeyPlugin::onSetLyricFontRequested);
    connect(m_popupWidget, &InformationPopup::setBackColorRequested, this, &ShowKeyPlugin::onSetBackColorRequested);
    connect(m_popupWidget, &InformationPopup::getLyricRequested, this, &ShowKeyPlugin::onGetLyricRequested);
    connect(m_pluginWidget->getting_music_widget, &InformationGetmusic::musicDownloaded, this, [this](const QString &filePath, const QString &fileName)
    {
        m_pluginWidget->play_files.append(filePath);
        m_pluginWidget->play_files_simple.append(fileName + ".mp3");
        rebuildPlaylistModel();
        resizeCarrier();
    });

    connect(m_popupWidget, &InformationPopup::loaderSettingRequested, this, [this]()
    {
        if (play_main->isHosted())
        {
            QMessageBox::information(nullptr, tr("提示"),
                tr("当前由 Easy_Desktop 提供 loader，\n请在 Easy_Desktop 的\"高级设置\"中修改。"));
            return;
        }
        MusicIsland_Loader_Dialog::showDialog(nullptr);
    });
}
void ShowKeyPlugin::timer_update()
{
    if (!m_lyricLoaded || m_lyrics.isEmpty() || play_main->state() != MusicPlayer::PlayingState)
    {
        return;
    }
    refreshLyricDisplay();
}
void ShowKeyPlugin::refreshLyricDisplay(qint64 pos_ms)
{
    if (!m_pluginWidget || !m_popupWidget || m_lyrics.isEmpty())
    {
        return;
    }
    if (pos_ms < 0)
    {
        pos_ms = play_main->position();
    }
    updateLyricsIDByPosition(pos_ms);
    QString curLyric = m_lyrics.at(lyricsID).second;
    QString nextLyric = (lyricsID + 1 < m_lyrics.size()) ? m_lyrics.at(lyricsID + 1).second : QString();
    m_popupWidget->show_lyric->setText(curLyric);
    m_popupWidget->show_lyric_next->setText(nextLyric);
    m_pluginWidget->lyric_main_1->setText(curLyric);
    m_pluginWidget->lyric_main_2->setText(nextLyric);
    broadcastLyric(curLyric, nextLyric);
}
void ShowKeyPlugin::updateLyricTimerState()
{
    bool shouldRun = m_lyricLoaded && !m_lyrics.isEmpty() && play_main->state() == MusicPlayer::PlayingState;
    if (shouldRun)
    {
        if (!update_timer->isActive())
        {
            update_timer->start();
        }
    }
    else if (update_timer->isActive())
    {
        update_timer->stop();
    }
    if (!shouldRun && m_lyricLoaded && !m_lyrics.isEmpty())
    {
        refreshLyricDisplay();
    }
}
void ShowKeyPlugin::timer_to_do()
{
    if (m_waitWay == 1)
    {
        m_pluginWidget->already_start = true;
        fadeIn();
        play_main->play();
    }
    else if (m_waitWay == 2)
    {
        fadeOut([this]()
        {
            play_main->pause();
            m_pluginWidget->already_start = false;
        });
    }
    else if (m_waitWay == 3)
    {
        m_pluginWidget->already_start = false;
        play_main->stop();
    }
    to_do_timer->stop();
}
void ShowKeyPlugin::onPositionChanged(qint64 pos)
{
    if (!m_popupWidget)
    {
        return;
    }
    qint64 dur = play_main->duration();
    m_popupWidget->m_cachedPosition = pos;
    m_popupWidget->m_cachedDuration = dur;
    if (!m_popupWidget->m_positionChanging)
    {
        m_popupWidget->m_updating = true;
        m_popupWidget->set_music_time_main->setValue(dur > 0 ? int(pos * 100 / dur) : 0);
        m_popupWidget->m_updating = false;
    }
    int hh = int(pos / 3600000);
    int mm = int((pos % 3600000) / 60000);
    int ss = int((pos % 60000) / 1000);
    m_popupWidget->h = hh;
    m_popupWidget->m = mm;
    m_popupWidget->s = ss;
    m_popupWidget->setmusic_time->setText(tr("进度条\n%1:%2:%3").arg(hh).arg(mm).arg(ss));
    int dh = int(dur / 3600000);
    int dm = int((dur % 3600000) / 60000);
    int ds = int((dur % 60000) / 1000);
    m_pluginWidget->show_name->setText(QStringLiteral("正在播放:") + m_popupWidget->now_music_name
        + QStringLiteral("\n") + QString("%1:%2:%3/%4:%5:%6").arg(hh).arg(mm).arg(ss).arg(dh).arg(dm).arg(ds));
}
void ShowKeyPlugin::onStateChanged(int state)
{
    updateLyricTimerState();
    if (state != MusicPlayer::PausedState || !play_main->isFinished())
    {
        return;
    }
    if (!m_pluginWidget || m_pluginWidget->play_files.isEmpty())
    {
        return;
    }
    int size = m_pluginWidget->play_files.size();
    int cur = m_popupWidget->now_playing;
    switch (m_popupWidget->the_way_of_playing)
    {
        case 1:
        {
            int next = (cur + 1) % size;
            switchToTrack(next, true);
            break;
        }
        case 2:
        {
            switchToTrack(cur, true);
            break;
        }
        case 3:
        {
            int next = (size == 1) ? 0 : QRandomGenerator::global()->bounded(size);
            switchToTrack(next, true);
            break;
        }
        case 4:
        {
            double p = double(m_popupWidget->p);
            double q = double(m_popupWidget->q == 0 ? 1 : m_popupWidget->q);
            double n = double(m_popupWidget->n);
            double b = double(m_popupWidget->b);
            double val = (p / q) * std::pow(double(cur), n) + b;
            if (std::isnan(val) || std::isinf(val))
            {
                val = 0;
            }
            int next = qBound(0, int(val), size - 1);
            switchToTrack(next, true);
            break;
        }
        default:
        {
            break;
        }
    }
}
void ShowKeyPlugin::onPlayerError(const QString &msg)
{
    if (!m_tipsWidget)
    {
        return;
    }
    m_tipsWidget->setText(tr("播放器不可用: %1").arg(msg));
}
void ShowKeyPlugin::onBackClicked()
{
    if (m_pluginWidget->play_files.isEmpty())
    {
        return;
    }
    int idx = m_popupWidget->now_playing - 1;
    if (idx < 0)
    {
        idx = m_pluginWidget->play_files.size() - 1;
    }
    switchToTrack(idx, m_pluginWidget->already_start);
}
void ShowKeyPlugin::onNextClicked()
{
    if (m_pluginWidget->play_files.isEmpty())
    {
        return;
    }
    int idx = m_popupWidget->now_playing + 1;
    if (idx >= m_pluginWidget->play_files.size())
    {
        idx = 0;
    }
    switchToTrack(idx, m_pluginWidget->already_start);
}
void ShowKeyPlugin::onPlayPauseClicked()
{
    if (m_pluginWidget->play_files.isEmpty())
    {
        return;
    }
    m_pluginWidget->already_start = !m_pluginWidget->already_start;
    if (m_pluginWidget->already_start)
    {
        fadeIn();
        play_main->play();
    }
    else
    {
        fadeOut([this]()
        {
            play_main->pause();
        });
    }
}
void ShowKeyPlugin::onLayoutChanged()
{
    if (m_proxyInter)
    {
        m_proxyInter->itemRemoved(this, pluginName());
        m_proxyInter->itemAdded(this, pluginName());
    }
    resizeCarrier();
}
void ShowKeyPlugin::onPlaylistChanged()
{
    rebuildPlaylistModel();
    resizeCarrier();
}
void ShowKeyPlugin::onSeekRequested(qint64 target_ms)
{
    if (target_ms < 0)
    {
        target_ms = 0;
    }
    qint64 dur = play_main->duration();
    if (dur > 0 && target_ms > dur)
    {
        target_ms = dur;
    }
    play_main->setPosition(target_ms);
    updateLyricsIDByPosition(target_ms);
    onPositionChanged(target_ms);
}
void ShowKeyPlugin::onVolumeChanged(int v)
{
    if (m_fadeAnim)
    {
        m_fadeAnim->stop();
        delete m_fadeAnim;
        m_fadeAnim = nullptr;
        m_fading = false;
    }
    play_main->setVolume(v);
}
void ShowKeyPlugin::onSpeedChanged(int v)
{
    play_main->setPlaybackRate(qreal(v) / 100.0);
}
void ShowKeyPlugin::onPitchChanged(int v)
{
    play_main->setPitch(qreal(v) / 100.0);
}
void ShowKeyPlugin::onSearchRequested(const QString &keyword)
{
    if (!m_pluginWidget || !m_pluginWidget->getting_music_widget)
    {
        return;
    }
    m_pluginWidget->getting_music_widget->doing_getting = false;
    m_pluginWidget->getting_music_widget->show();
    m_pluginWidget->getting_music_widget->do_search(keyword);
}
void ShowKeyPlugin::onTrackDoubleClicked(int row)
{
    if (row < 0 || row >= m_pluginWidget->play_files.size())
    {
        return;
    }
    switchToTrack(row, true);
}
void ShowKeyPlugin::onCleanAllRequested()
{
    play_main->stop();
    play_main->clearMedia();
    m_pluginWidget->play_files.clear();
    m_pluginWidget->play_files_simple.clear();
    m_pluginWidget->already_start = false;
    m_popupWidget->now_playing = 0;
    m_popupWidget->now_music_name.clear();
    m_popupWidget->listmodel->setStringList(m_pluginWidget->play_files_simple);
    m_popupWidget->show_music->setModel(m_popupWidget->listmodel);
    m_popupWidget->show_music->setEditTriggers(QListView::NoEditTriggers);
    m_lyrics.clear();
    lyricsID = 0;
    m_lyricLoaded = false;
    m_popupWidget->show_lyric->setText(QString());
    m_popupWidget->show_lyric_next->setText(QString());
    m_pluginWidget->lyric_main_1->setText(QString());
    m_pluginWidget->lyric_main_2->setText(QString());
    resizeCarrier();
}
void ShowKeyPlugin::onRemoveTrackRequested(int row)
{
    if (row < 0 || row >= m_pluginWidget->play_files.size())
    {
        return;
    }
    bool wasCurrent = (row == m_popupWidget->now_playing);
    m_pluginWidget->play_files.removeAt(row);
    m_pluginWidget->play_files_simple.removeAt(row);
    if (wasCurrent)
    {
        if (m_pluginWidget->play_files.isEmpty())
        {
            onCleanAllRequested();
            return;
        }
        int newIdx = qBound(0, m_popupWidget->now_playing, m_pluginWidget->play_files.size() - 1);
        switchToTrack(newIdx, m_pluginWidget->already_start);
    }
    rebuildPlaylistModel();
}
void ShowKeyPlugin::onDeleteFileRequested(int row)
{
    if (row < 0 || row >= m_pluginWidget->play_files.size())
    {
        return;
    }
    QString filePath = m_pluginWidget->play_files[row];
    QFile::remove(filePath);
    QString lrcPath = filePath;
    int dotIdx = lrcPath.lastIndexOf(".");
    if (dotIdx >= 0)
    {
        lrcPath.truncate(dotIdx);
    }
    lrcPath.append(".lrc");
    if (QFile::exists(lrcPath))
    {
        QMessageBox MBox;
        MBox.setWindowTitle(tr("是否删除歌词文件"));
        MBox.setText(tr("是否删除歌词文件"));
        QPushButton *noBtn = MBox.addButton(tr("否"), QMessageBox::RejectRole);
        QPushButton *yesBtn = MBox.addButton(tr("是"), QMessageBox::AcceptRole);
        MBox.exec();
        if (MBox.clickedButton() == yesBtn)
        {
            QFile::remove(lrcPath);
        }
        Q_UNUSED(noBtn);
    }
    onRemoveTrackRequested(row);
}
void ShowKeyPlugin::onOpenFileLocationRequested(int row)
{
    if (row < 0 || row >= m_pluginWidget->play_files.size())
    {
        return;
    }

    QString filePath = m_pluginWidget->play_files[row];
    QString command = open_file_location_command;
    QString file_for_bash;
    if (!filePath.contains('\''))
    {
        file_for_bash = QString("'%1'").arg(filePath);
    }
    else
    {
        QString escaped = filePath;
        escaped.replace("'", "'\\''");
        file_for_bash = QString("'%1'").arg(escaped);
    }
    QString process_str;
    if (command.contains("%F"))
    {
        process_str = command;
        process_str.replace("%F", file_for_bash);
    }
    else
    {
        process_str = command + " " + file_for_bash;
    }

    My_Linux_Libs::make_command(QFileInfo(m_pluginWidget->play_files[row]).path(), process_str);
}
void ShowKeyPlugin::onOpenFileLocationSettingRequested()
{
    bool ok = false;
    QString cmd = QInputDialog::getText(nullptr, tr("打开文件所在位置命令"),
                                        tr("用 %F 代表文件路径："),
                                        QLineEdit::Normal, open_file_location_command, &ok);
    if (!ok)
    {
        return;
    }
    open_file_location_command = cmd.trimmed();
}
void ShowKeyPlugin::onMoveUpRequested(int row)
{
    if (row <= 0 || row >= m_pluginWidget->play_files.size())
    {
        return;
    }
    int nowPlaying = m_popupWidget->now_playing;
    if (nowPlaying == row)
    {
        m_popupWidget->now_playing = row - 1;
    }
    else if (nowPlaying == row - 1)
    {
        m_popupWidget->now_playing = row;
    }
    m_pluginWidget->play_files.swapItemsAt(row - 1, row);
    m_pluginWidget->play_files_simple.swapItemsAt(row - 1, row);
    rebuildPlaylistModel();
    m_popupWidget->show_music->setCurrentIndex(m_popupWidget->listmodel->index(row - 1));
}
void ShowKeyPlugin::onMoveDownRequested(int row)
{
    if (row < 0 || row >= m_pluginWidget->play_files.size() - 1)
    {
        return;
    }
    int nowPlaying = m_popupWidget->now_playing;
    if (nowPlaying == row)
    {
        m_popupWidget->now_playing = row + 1;
    }
    else if (nowPlaying == row + 1)
    {
        m_popupWidget->now_playing = row;
    }
    m_pluginWidget->play_files.swapItemsAt(row, row + 1);
    m_pluginWidget->play_files_simple.swapItemsAt(row, row + 1);
    rebuildPlaylistModel();
    m_popupWidget->show_music->setCurrentIndex(m_popupWidget->listmodel->index(row + 1));
}
void ShowKeyPlugin::onWaitToDoRequested(int way, int ms)
{
    if (way == 4)
    {
        to_do_timer->stop();
        return;
    }
    m_waitWay = way;
    if (ms <= 0)
    {
        return;
    }
    to_do_timer->setInterval(ms);
    to_do_timer->start();
}
void ShowKeyPlugin::onLyricModeChanged(int mode)
{
    if (mode == 1)
    {
        m_pluginWidget->lyric_show->resize(700, 90);
        m_pluginWidget->lyric_show->lyric_can_move = true;
    }
    else if (mode == 2)
    {
        m_pluginWidget->lyric_show->resize(0, 0);
    }
    else if (mode == 3)
    {
        m_pluginWidget->lyric_show->resize(700, 90);
        m_pluginWidget->lyric_show->lyric_can_move = false;
    }
}
void ShowKeyPlugin::onSetLyricFontRequested()
{
    bool ok = false;
    QFont newFont = QFontDialog::getFont(&ok, lyric_font, nullptr);
    if (!ok)
    {
        return;
    }
    QColor newColor = QColorDialog::getColor(lyric_color, nullptr);
    if (!newColor.isValid())
    {
        return;
    }
    lyric_font = newFont;
    lyric_color = newColor;
    m_pluginWidget->lyric_main_1->setFont(lyric_font);
    m_pluginWidget->lyric_main_2->setFont(lyric_font);
    m_pluginWidget->lyric_main_1->setStyleSheet(QString("color:%1").arg(lyric_color.name()));
    m_pluginWidget->lyric_main_2->setStyleSheet(QString("color:%1").arg(lyric_color.name()));
}
void ShowKeyPlugin::onSetBackColorRequested()
{
    QColor newColor = QColorDialog::getColor(back_color, nullptr);
    if (!newColor.isValid())
    {
        return;
    }
    bool ok = false;
    int alpha = QInputDialog::getInt(nullptr, tr("透明度Alpha(0~255)"), tr("透明度Alpha(0~255)"), newColor.alpha(), 0, 255, 1, &ok);
    if (!ok)
    {
        return;
    }
    newColor.setAlpha(alpha);
    back_color = newColor;
    applyStyle();
}
void ShowKeyPlugin::onGetLyricRequested()
{
    int row = m_popupWidget->show_music->currentIndex().row();
    if (row < 0 || row >= m_pluginWidget->play_files.size())
    {
        return;
    }
    auto *gm = m_pluginWidget->getting_music_widget;
    gm->s_music_name = m_pluginWidget->play_files_simple[row];
    QString path = m_pluginWidget->play_files[row];
    int dotIdx = path.lastIndexOf(".");
    if (dotIdx >= 0)
    {
        path.truncate(dotIdx);
    }
    path.append(".lrc");
    gm->m_lyricTargetPath = path;
    gm->get_music_way = 2;
    gm->show();
    gm->do_search(gm->s_music_name);
}
void ShowKeyPlugin::onGettingMusicChanged()
{
}
void ShowKeyPlugin::switchToTrack(int idx, bool autoPlay)
{
    if (m_pluginWidget->play_files.isEmpty())
    {
        return;
    }
    if (idx < 0 || idx >= m_pluginWidget->play_files.size())
    {
        return;
    }
    m_popupWidget->now_playing = idx;
    m_popupWidget->now_music_name = m_pluginWidget->play_files_simple[idx];
    m_popupWidget->show_music->setCurrentIndex(m_popupWidget->listmodel->index(idx));
    play_main->setMedia(QUrl::fromLocalFile(m_pluginWidget->play_files[idx]));
    m_pluginWidget->already_start = autoPlay;
    if (autoPlay)
    {
        fadeIn();
        play_main->play();
    }
    loadLyricForCurrentTrack();
}
void ShowKeyPlugin::loadLyricForCurrentTrack()
{
    m_lyrics.clear();
    lyricsID = 0;
    m_lyricLoaded = false;
    m_popupWidget->show_lyric->setText(QString());
    m_popupWidget->show_lyric_next->setText(QString());
    m_pluginWidget->lyric_main_1->setText(QString());
    m_pluginWidget->lyric_main_2->setText(QString());
    if (m_pluginWidget->play_files.isEmpty())
    {
        updateLyricTimerState();
        return;
    }
    int idx = qBound(0, m_popupWidget->now_playing, m_pluginWidget->play_files.size() - 1);
    QString filesUrl = m_pluginWidget->play_files[idx];
    int dotIdx = filesUrl.lastIndexOf(".");
    if (dotIdx >= 0)
    {
        filesUrl.truncate(dotIdx);
    }
    filesUrl.append(".lrc");
    QFile file(filesUrl);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        m_popupWidget->show_lyric->setText(QStringLiteral("无歌词"));
        m_pluginWidget->lyric_main_1->setText(QStringLiteral("无歌词"));
        m_lyricLoaded = true;
        updateLyricTimerState();
        return;
    }
    QRegularExpression re(QStringLiteral("\\[(\\d+)?:(\\d+)?(\\.\\d+)?\\](.*)?"));
    QVector<QPair<qint64, QString> > parsed;
    while (!file.atEnd())
    {
        QByteArray line = file.readLine();
        QString lineStr = QString::fromUtf8(line).trimmed();
        QRegularExpressionMatch m = re.match(lineStr);
        if (m.hasMatch())
        {
            qint64 totalTime = m.captured(1).toLongLong() * 60000 + m.captured(2).toLongLong() * 1000;
            if (!m.captured(3).isEmpty())
            {
                QString msStr = m.captured(3);
                msStr.remove(QChar('.'));
                while (msStr.size() < 3)
                {
                    msStr.append(QChar('0'));
                }
                totalTime += msStr.left(3).toLongLong();
            }
            QString currentText = m.captured(4);
            parsed.append(QPair<qint64, QString>(totalTime, currentText));
        }
    }
    file.close();
    std::sort(parsed.begin(), parsed.end(), [](const QPair<qint64, QString> &a, const QPair<qint64, QString> &b)
    {
        return a.first < b.first;
    });
    m_lyrics = parsed;
    m_lyricLoaded = true;
    if (m_lyrics.isEmpty())
    {
        m_popupWidget->show_lyric->setText(QStringLiteral("无歌词"));
        m_pluginWidget->lyric_main_1->setText(QStringLiteral("无歌词"));
    }
    updateLyricTimerState();
}
void ShowKeyPlugin::updateLyricsIDByPosition(qint64 pos_ms)
{
    if (m_lyrics.isEmpty())
    {
        lyricsID = 0;
        return;
    }
    int lo = 0;
    int hi = m_lyrics.size() - 1;
    int idx = 0;
    while (lo <= hi)
    {
        int mid = (lo + hi) / 2;
        if (m_lyrics[mid].first <= pos_ms)
        {
            idx = mid;
            lo = mid + 1;
        }
        else
        {
            hi = mid - 1;
        }
    }
    lyricsID = idx;
}
void ShowKeyPlugin::broadcastLyric(const QString &text1, const QString &text2)
{
    if (!m_dbusEnabled || !m_dbusLoader)
    {
        return;
    }
    m_dbusLoader->emitSignal(QStringLiteral("/music/island"), QStringLiteral("music.island"), QStringLiteral("lyric1"), {text1});
    m_dbusLoader->emitSignal(QStringLiteral("/music/island"), QStringLiteral("music.island"), QStringLiteral("lyric2"), {text2});
}
void ShowKeyPlugin::rebuildPlaylistModel()
{
    m_popupWidget->listmodel->setStringList(m_pluginWidget->play_files_simple);
    m_popupWidget->show_music->setModel(m_popupWidget->listmodel);
    m_popupWidget->show_music->setEditTriggers(QListView::NoEditTriggers);
    m_popupWidget->show_music->setSpacing(0);
    if (m_pluginWidget->play_files.isEmpty())
    {
        m_popupWidget->now_playing = 0;
        m_popupWidget->now_music_name.clear();
        return;
    }
    int idx = qBound(0, m_popupWidget->now_playing, m_pluginWidget->play_files.size() - 1);
    m_popupWidget->now_playing = idx;
    m_popupWidget->show_music->setCurrentIndex(m_popupWidget->listmodel->index(idx));
    m_popupWidget->now_music_name = m_pluginWidget->play_files_simple[idx];
    if (!m_pluginWidget->already_start && m_pluginWidget->play_files.size() == 1)
    {
        play_main->setMedia(QUrl::fromLocalFile(m_pluginWidget->play_files[0]));
        loadLyricForCurrentTrack();
    }
}
void ShowKeyPlugin::fadeIn()
{
    if (!play_main->isAttached())
    {
        return;
    }
    if (m_fadeAnim)
    {
        m_fadeAnim->stop();
        delete m_fadeAnim;
        m_fadeAnim = nullptr;
    }
    m_fadeAnim = new QVariantAnimation(this);
    m_fadeAnim->setDuration(400);
    m_fadeAnim->setStartValue(0);
    m_fadeAnim->setEndValue(m_popupWidget->set_volume_main->value());
    m_fading = true;
    connect(m_fadeAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v)
    {
        play_main->setVolume(v.toInt());
    });
    connect(m_fadeAnim, &QVariantAnimation::finished, this, [this]()
    {
        m_fading = false;
        delete m_fadeAnim;
        m_fadeAnim = nullptr;
    });
    m_fadeAnim->start();
}
void ShowKeyPlugin::fadeOut(std::function<void()> onFinished)
{
    if (!play_main->isAttached())
    {
        if (onFinished)
        {
            onFinished();
        }
        return;
    }
    if (m_fadeAnim)
    {
        m_fadeAnim->stop();
        delete m_fadeAnim;
        m_fadeAnim = nullptr;
    }
    m_fadeAnim = new QVariantAnimation(this);
    m_fadeAnim->setDuration(400);
    m_fadeAnim->setStartValue(play_main->volume());
    m_fadeAnim->setEndValue(0);
    m_fading = true;
    connect(m_fadeAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v)
    {
        play_main->setVolume(v.toInt());
    });
    connect(m_fadeAnim, &QVariantAnimation::finished, this, [this, onFinished]()
    {
        m_fading = false;
        delete m_fadeAnim;
        m_fadeAnim = nullptr;
        if (onFinished)
        {
            onFinished();
        }
    });
    m_fadeAnim->start();
}
void ShowKeyPlugin::resizeCarrier()
{
    if (!m_popupWidget || !m_pluginWidget)
    {
        return;
    }
    int target = m_pluginWidget->play_files_simple.isEmpty() ? 200 : 500;
    if (m_popupWidget->size_x_this != target)
    {
        m_popupWidget->size_x_this = target;
        if (m_update_sender)
        {
            m_update_sender->Send();
        }
    }
}

void ShowKeyPlugin::applyStyle()
{
    if (!m_popupWidget || !m_pluginWidget || !m_tipsWidget) return;

    QString hexColor = color.name();
    
    QString listQss = QString(
        "QScrollBar:vertical { border: none; background: rgba(0,0,0,0); width: 8px; margin: 0px; } "
        "QScrollBar::handle:vertical { background: rgba(128,128,128,150); border-radius: 4px; min-height: 20px; } "
        "QScrollBar::handle:vertical:hover { background: rgba(128,128,128,200); } "
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; border: none; background: none; } "
        "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: none; } "
        "QListView { background: transparent; color: %1; border: none; outline: none; } "
        "QListView::item:hover { background: rgba(255,255,255,100); border-left: 3px solid rgb(0,85,255); color: %1; } "
        "QListView::item:selected { background: rgba(0,170,255,255); color: rgb(255,255,255); }"
    ).arg(hexColor);
    m_popupWidget->show_music->setStyleSheet(listQss);
    m_pluginWidget->getting_music_widget->show_reply_music->setStyleSheet(listQss);

    QString btnQss = QString(
        "QPushButton{background:rgba(0,0,0,25);color:%1;border:none;border-radius:10px;padding:3px;}"
        "QPushButton:hover{background:rgba(0,0,0,100);color:%1;}"
    ).arg(hexColor);
    m_popupWidget->get_music_button->setStyleSheet(btnQss);

    QString lyricQss = QString("font-size:20px;color:%1").arg(lyric_color.name());
    m_pluginWidget->lyric_main_1->setStyleSheet(lyricQss);
    m_pluginWidget->lyric_main_2->setStyleSheet(lyricQss);

    QString textQss = QString("color:%1;").arg(hexColor);
    m_pluginWidget->show_name->setStyleSheet(textQss);
    m_tipsWidget->setStyleSheet(textQss);
    m_popupWidget->name->setStyleSheet(textQss);
    m_popupWidget->show_lyric->setStyleSheet(textQss);
    m_popupWidget->show_lyric_next->setStyleSheet(textQss);
    m_popupWidget->get_music_text->setStyleSheet(textQss);
    m_pluginWidget->getting_music_widget->name->setStyleSheet(textQss);
    m_pluginWidget->getting_music_widget->setvolume->setTextColor(color);
    m_pluginWidget->getting_music_widget->setmusic_time->setTextColor(color);
    m_pluginWidget->getting_music_widget->setmusic_speed->setTextColor(color);
    m_pluginWidget->getting_music_widget->setmusic_pitch->setTextColor(color);

    m_popupWidget->setvolume->setTextColor(color);
    m_popupWidget->setmusic_time->setTextColor(color);
    m_popupWidget->setmusic_speed->setTextColor(color);
    m_popupWidget->setmusic_pitch->setTextColor(color);

    m_pluginWidget->lyric_show->only_look->setStyleSheet(QString("background:rgba(%1,%2,%3,%4)")
        .arg(back_color.red()).arg(back_color.green()).arg(back_color.blue()).arg(back_color.alpha()));
}

void ShowKeyPlugin::disable_plugin()
{
    if (play_main)
    {
        play_main->pause();
    }
    if (!m_pluginWidget || !m_popupWidget)
    {
        return;
    }
    m_pluginWidget->already_start = false;
    if (m_pluginWidget->getting_music_widget)
    {
        m_pluginWidget->getting_music_widget->close();
        m_pluginWidget->getting_music_widget->doing_getting = false;
    }
    m_popupWidget->lyric_show->setIconVisibleInMenu(false);
    m_popupWidget->lyric_hide->setIconVisibleInMenu(true);
    m_popupWidget->lyric_move->setIconVisibleInMenu(false);
    m_popupWidget->the_way_of_lyric = 2;
    m_pluginWidget->lyric_show->resize(0, 0);
}
void ShowKeyPlugin::loadLoaderPathsFromSettings()
{
    QDir().mkpath(QDir::homePath() + "/.config/music-island");
    QSettings s(QDir::homePath() + "/.config/music-island/loader.ini", QSettings::IniFormat);
    s.setIniCodec("UTF-8");
    s.beginGroup("paths");
    if (s.contains("Qt5Network")) { Global_Loader::defaultPath_Qt5Network = s.value("Qt5Network").toString(); }
    if (s.contains("libpulse")) { Global_Loader::defaultPath_libpulse = s.value("libpulse").toString(); }
    if (s.contains("libpulse_simple")) { Global_Loader::defaultPath_libpulse_simple = s.value("libpulse_simple").toString(); }
    if (s.contains("libasound")) { Global_Loader::defaultPath_libasound = s.value("libasound").toString(); }
    if (s.contains("dbus1")) { Global_Loader::defaultPath_dbus1 = s.value("dbus1").toString(); }
    if (s.contains("X11")) { Global_Loader::defaultPath_X11 = s.value("X11").toString(); }
    if (s.contains("libavformat")) { Global_Loader::defaultPath_libavformat = s.value("libavformat").toString(); }
    if (s.contains("libavcodec")) { Global_Loader::defaultPath_libavcodec = s.value("libavcodec").toString(); }
    if (s.contains("libavutil")) { Global_Loader::defaultPath_libavutil = s.value("libavutil").toString(); }
    if (s.contains("libswscale")) { Global_Loader::defaultPath_libswscale = s.value("libswscale").toString(); }
    if (s.contains("libswresample")) { Global_Loader::defaultPath_libswresample = s.value("libswresample").toString(); }
    if (s.contains("libavfilter")) { Global_Loader::defaultPath_libavfilter = s.value("libavfilter").toString(); }
    s.endGroup();
    s.beginGroup("sizes");
    if (s.contains("QNetworkAccessManager")) { Global_Loader::size_QNetworkAccessManager = s.value("QNetworkAccessManager").toULongLong(); }
    if (s.contains("QNetworkRequest")) { Global_Loader::size_QNetworkRequest = s.value("QNetworkRequest").toULongLong(); }
    s.endGroup();
}
void ShowKeyPlugin::ensureDataDir()
{
    QDir().mkpath(QDir::homePath() + "/.local/lib/music-island-c++p");
    QString p1 = QDir::homePath() + "/.local/lib/music-island-c++p/data.txt";
    QString p2 = QDir::homePath() + "/.local/lib/music-island-c++p/data2.txt";
    if (!QFile::exists(p1))
    {
        QFile f(p1);
        f.open(QIODevice::WriteOnly);
        f.close();
    }
    if (!QFile::exists(p2))
    {
        QFile f(p2);
        f.open(QIODevice::WriteOnly);
        f.close();
    }
}
void ShowKeyPlugin::load()
{
    ensureDataDir();
    if (play_main)
    {
        play_main->stop();
        play_main->clearMedia();
    }
    m_pluginWidget->already_start = false;
    m_popupWidget->now_music_name.clear();
    m_popupWidget->now_playing = 0;
    m_pluginWidget->play_files_simple.clear();
    m_pluginWidget->play_files.clear();
    m_lyrics.clear();
    lyricsID = 0;
    m_lyricLoaded = false;
    m_loadedSeekMs = 0;
    m_loadedTotalMs = 0;
    m_loadedSeekPercent = 0;
    m_pendingSeekMs = -1;
    m_popupWidget->show_lyric->setText(QString());
    m_popupWidget->show_lyric_next->setText(QString());
    m_pluginWidget->lyric_main_1->setText(QString());
    m_pluginWidget->lyric_main_2->setText(QString());
    QString dataPath = QDir::homePath() + "/.local/lib/music-island-c++p/data.txt";
    std::ifstream f(dataPath.toStdString());
    if (f.is_open())
    {
        std::string s;
        int idx = -1;
        while (std::getline(f, s))
        {
            idx++;
            switch (idx)
            {
                case 0: break;
                case 1: { m_popupWidget->set_volume_main->setValue(std::atoi(s.c_str())); break; }
                case 2: { m_loadedSeekPercent = std::atoi(s.c_str()); break; }
                case 3: { m_loadedTotalMs = std::atoll(s.c_str()); break; }
                case 4: { m_popupWidget->set_music_speed_main->setValue(std::atoi(s.c_str())); break; }
                case 5: { m_popupWidget->now_playing = std::atoi(s.c_str()); break; }
                case 6:
                {
                    m_popupWidget->the_way_of_playing = std::atoi(s.c_str());
                    m_popupWidget->action_all->setIconVisibleInMenu(m_popupWidget->the_way_of_playing == 1);
                    m_popupWidget->action_this->setIconVisibleInMenu(m_popupWidget->the_way_of_playing == 2);
                    m_popupWidget->action_random->setIconVisibleInMenu(m_popupWidget->the_way_of_playing == 3);
                    m_popupWidget->action_math_way->setIconVisibleInMenu(m_popupWidget->the_way_of_playing == 4);
                    break;
                }
                case 7: { m_popupWidget->p = std::atoi(s.c_str()); break; }
                case 8: { m_popupWidget->q = std::atoi(s.c_str()); break; }
                case 9: { m_popupWidget->n = std::atoi(s.c_str()); break; }
                case 10: { m_popupWidget->b = std::atoi(s.c_str()); break; }
                default:
                {
                    QString path = QString::fromStdString(s);
                    m_pluginWidget->play_files.append(path);
                    QUrl url(path);
                    m_pluginWidget->play_files_simple.append(url.fileName());
                    break;
                }
            }
        }
        f.close();
    }
    m_loadedSeekMs = (m_loadedTotalMs > 0) ? qint64(double(m_loadedSeekPercent) / 100.0 * m_loadedTotalMs) : 0;
    m_popupWidget->listmodel->setStringList(m_pluginWidget->play_files_simple);
    m_popupWidget->show_music->setModel(m_popupWidget->listmodel);
    m_popupWidget->show_music->setEditTriggers(QListView::NoEditTriggers);
    m_popupWidget->show_music->setSpacing(0);
    if (!m_pluginWidget->play_files.isEmpty())
    {
        int idx2 = qBound(0, m_popupWidget->now_playing, m_pluginWidget->play_files.size() - 1);
        m_popupWidget->now_playing = idx2;
        m_popupWidget->show_music->setCurrentIndex(m_popupWidget->listmodel->index(idx2));
        m_popupWidget->now_music_name = m_popupWidget->listmodel->data(m_popupWidget->listmodel->index(idx2), Qt::DisplayRole).toString();
    }
    QString data2Path = QDir::homePath() + "/.local/lib/music-island-c++p/data2.txt";
    std::ifstream f2(data2Path.toStdString());
    if (f2.is_open())
    {
        std::string s;
        int idx = -1;
        while (std::getline(f2, s))
        {
            idx++;
            switch (idx)
            {
                case 0: break;
                case 1: { font.fromString(QString::fromStdString(s)); break; }
                case 2: { color.setNamedColor(QString::fromStdString(s)); break; }
                case 3: { m_popupWidget->the_way_of_lyric = std::atoi(s.c_str()); break; }
                case 4: { lyric_font.fromString(QString::fromStdString(s)); break; }
                case 5: { lyric_color.setNamedColor(QString::fromStdString(s)); break; }
                case 6: { m_pluginWidget->the_way_of_choose_type = std::atoi(s.c_str()); break; }
                case 7: { int r = std::atoi(s.c_str()); back_color.setRed(r); break; }
                case 8: { int g = std::atoi(s.c_str()); back_color.setGreen(g); break; }
                case 9: { int bb = std::atoi(s.c_str()); back_color.setBlue(bb); break; }
                case 10: { int a = std::atoi(s.c_str()); back_color.setAlpha(a); break; }
                case 11: { m_pluginWidget->the_way_of_choose_pos = std::atoi(s.c_str()); break; }
                case 12: { m_pluginWidget->getting_music_widget->set_volume_main->setValue(std::atoi(s.c_str())); break; }
                case 13: { m_pluginWidget->getting_music_widget->set_music_time_main->setValue(std::atoi(s.c_str())); break; }
                case 14: { m_pluginWidget->getting_music_widget->set_music_speed_main->setValue(std::atoi(s.c_str())); break; }
                case 15: { m_popupWidget->set_music_pitch_main->setValue(std::atoi(s.c_str())); break; }
                default: break;
            }
        }
        f2.close();
    }
    if (!font.toString().isEmpty())
    {
        m_popupWidget->setvolume->setTextFont(font);
        m_popupWidget->setmusic_time->setTextFont(font);
        m_popupWidget->setmusic_speed->setTextFont(font);
        m_popupWidget->setmusic_pitch->setTextFont(font);
        m_popupWidget->show_music->setFont(font);
        m_popupWidget->show_lyric->setFont(font);
        m_popupWidget->show_lyric_next->setFont(font);
        m_tipsWidget->setFont(font);
        m_pluginWidget->show_name->setFont(font);
    }
    if (color.isValid())
    {
        applyStyle();
    }
    if (lyric_font.toString().isEmpty())
    {
        lyric_font = m_pluginWidget->font();
    }
    m_pluginWidget->lyric_main_1->setFont(lyric_font);
    m_pluginWidget->lyric_main_2->setFont(lyric_font);
    applyStyle();
    if (m_pluginWidget->the_way_of_choose_type == 2)
    {
        m_pluginWidget->button_start_or_stop->setFixedSize(20, 20);
    }
    else
    {
        m_pluginWidget->button_start_or_stop->setFixedSize(23, 23);
    }
    if (m_pluginWidget->the_way_of_choose_pos == 2)
    {
        m_pluginWidget->Layout->setDirection(QBoxLayout::Down);
    }
    else
    {
        m_pluginWidget->Layout->setDirection(QBoxLayout::LeftToRight);
    }
    m_pluginWidget->setLayout(m_pluginWidget->Layout);
    if (m_popupWidget->the_way_of_lyric == 2)
    {
        m_pluginWidget->lyric_show->resize(0, 0);
    }
    else
    {
        m_pluginWidget->lyric_show->resize(700, 90);
        m_pluginWidget->lyric_show->lyric_can_move = (m_popupWidget->the_way_of_lyric == 1);
    }
    resizeCarrier();

    QSettings s(QDir::homePath() + "/.local/lib/music-island-c++p/file_manager.ini", QSettings::IniFormat);
    s.setIniCodec("UTF-8");
    s.beginGroup("file_manager");
    QString cmd = s.value("open_location_command").toString().trimmed();
    s.endGroup();
    if (cmd.isEmpty())
    {
        cmd = "dde-file-manager --show-item %F";
    }
    open_file_location_command = cmd;
}
void ShowKeyPlugin::applyLoadedData()
{
    if (!m_pluginWidget || !m_popupWidget)
    {
        return;
    }
    if (m_pluginWidget->play_files.isEmpty())
    {
        return;
    }
    int idx = qBound(0, m_popupWidget->now_playing, m_pluginWidget->play_files.size() - 1);
    m_popupWidget->now_playing = idx;
    m_popupWidget->now_music_name = m_pluginWidget->play_files_simple[idx];
    play_main->setMedia(QUrl::fromLocalFile(m_pluginWidget->play_files[idx]));
    loadLyricForCurrentTrack();
    onVolumeChanged(m_popupWidget->set_volume_main->value());
    onSpeedChanged(m_popupWidget->set_music_speed_main->value());
    onPitchChanged(m_popupWidget->set_music_pitch_main->value());
    m_pendingSeekMs = m_loadedSeekMs;
    auto conn = new QMetaObject::Connection();
    *conn = connect(play_main, &MusicPlayer::mediaStatusChanged, this,
        [this, conn](int s)
        {
            if (s == MusicPlayer::LoadedMedia && m_pendingSeekMs >= 0)
            {
                qint64 seekMs = m_pendingSeekMs;
                play_main->setPosition(seekMs);
                m_pendingSeekMs = -1;
                refreshLyricDisplay(seekMs);
                QObject::disconnect(*conn);
                delete conn;
            }
        });
}
void ShowKeyPlugin::save()
{
    ensureDataDir();
    QString p1 = QDir::homePath() + "/.local/lib/music-island-c++p/data.txt";
    std::ofstream f1(p1.toStdString());
    if (!f1.is_open())
    {
        return;
    }
    f1 << "//data" << "\n";
    f1 << m_popupWidget->set_volume_main->value() << "\n";
    f1 << m_popupWidget->set_music_time_main->value() << "\n";
    f1 << play_main->duration() << "\n";
    f1 << m_popupWidget->set_music_speed_main->value() << "\n";
    f1 << m_popupWidget->now_playing << "\n";
    f1 << m_popupWidget->the_way_of_playing << "\n";
    f1 << m_popupWidget->p << "\n";
    f1 << m_popupWidget->q << "\n";
    f1 << m_popupWidget->n << "\n";
    f1 << m_popupWidget->b << "\n";
    for (int i = 0; i < m_pluginWidget->play_files.size(); ++i)
    {
        f1 << m_pluginWidget->play_files[i].toStdString() << "\n";
    }
    f1.close();
    QString p2 = QDir::homePath() + "/.local/lib/music-island-c++p/data2.txt";
    std::ofstream f2(p2.toStdString());
    if (!f2.is_open())
    {
        return;
    }
    f2 << "//data2" << "\n";
    f2 << font.toString().toStdString() << "\n";
    f2 << color.name().toStdString() << "\n";
    f2 << m_popupWidget->the_way_of_lyric << "\n";
    f2 << lyric_font.toString().toStdString() << "\n";
    f2 << lyric_color.name().toStdString() << "\n";
    f2 << m_pluginWidget->the_way_of_choose_type << "\n";
    f2 << back_color.red() << "\n";
    f2 << back_color.green() << "\n";
    f2 << back_color.blue() << "\n";
    f2 << back_color.alpha() << "\n";
    f2 << m_pluginWidget->the_way_of_choose_pos << "\n";
    f2 << m_pluginWidget->getting_music_widget->set_volume_main->value() << "\n";
    f2 << m_pluginWidget->getting_music_widget->set_music_time_main->value() << "\n";
    f2 << m_pluginWidget->getting_music_widget->set_music_speed_main->value() << "\n";
    f2 << m_popupWidget->set_music_pitch_main->value() << "\n";
    f2.close();

    SecureSettings s(QDir::homePath() + "/.local/lib/music-island-c++p/file_manager.ini");
    s.setIniCodec("UTF-8");
    s.beginGroup("file_manager");
    if (open_file_location_command != "dde-file-manager --show-item %F") s.setValue("open_location_command", open_file_location_command);
    s.endGroup();
    s.syncSecure(true);
}
void ShowKeyPlugin::color_setting()
{
    QColor c = QColorDialog::getColor(color, nullptr);
    if (!c.isValid())
    {
        return;
    }
    color = c;
    applyStyle();
}
void ShowKeyPlugin::font_setting()
{
    bool ok = false;
    QFont newFont = QFontDialog::getFont(&ok, font, nullptr);
    if (!ok)
    {
        return;
    }
    font = newFont;
    m_popupWidget->setvolume->setTextFont(font);
    m_popupWidget->setmusic_time->setTextFont(font);
    m_popupWidget->setmusic_speed->setTextFont(font);
    m_popupWidget->setmusic_pitch->setTextFont(font);
    m_popupWidget->show_music->setFont(font);
    m_popupWidget->show_lyric->setFont(font);
    m_popupWidget->show_lyric_next->setFont(font);
    m_tipsWidget->setFont(font);
    m_pluginWidget->show_name->setFont(font);
}
