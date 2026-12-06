#ifndef SHOWKEYPLUGIN_H
#define SHOWKEYPLUGIN_H
#include <QObject>
#include <QTimer>
#include <QLabel>
#include <QVariantAnimation>
#include <QColor>
#include <QFont>
#include <QStringList>
#include <QVector>
#include <QPair>
#include <functional>
#include <memory>
#include "interfaces/dde-dock/v1.2.3/pluginsiteminterface.h"
#include "informationwidget.h"
#include "informationpopup.h"
#include "musicplayer.h"
class QNetwork_Loader_Interface;
class QDbus_Loader_Interface;
class ShowKeyPlugin : public QObject, PluginsItemInterface
{
    Q_OBJECT
    Q_INTERFACES(PluginsItemInterface)
    Q_PLUGIN_METADATA(IID "com.deepin.dock.PluginsItemInterface" FILE "music-island.json")
public:
    static QString open_file_location_command;

    explicit ShowKeyPlugin(QObject *parent = nullptr);
    ~ShowKeyPlugin() override;
    const QString pluginName() const override;
    const QString pluginDisplayName() const override;
    void init(PluginProxyInterface *proxyInter) override;
    QWidget *itemWidget(const QString &itemKey) override;
    QWidget *itemTipsWidget(const QString &itemKey) override;
    QWidget *itemPopupApplet(const QString &itemKey) override;
    bool pluginIsAllowDisable() override;
    bool pluginIsDisable() override;
    void pluginStateSwitched() override;
    bool pluginIsAllowUnload() override;
    void pluginUnload() override;
    void pluginGetCarrierQMenu(Carrier_Type carrier_type, QMenu *menu, P_Sender * const action_sender) override;
    QSize pluginSetWidgetSize(Carrier_Type carrier_type, bool *isValid) override;
    void pluginGetIsMouseInPluginCarrier(Carrier_Type carrier_type, bool result) override;
    void pluginGetSender(P_Sender * const update_sender, P_Sender * const send_data_sender) override;
    bool pluginSetShowCarrierCloseButton(Carrier_Type carrier_type, bool *isValid) override;
    void Trans_Update() override;
    void init_V_0_0_3(const QStringList &loaderNames, const P_Sender *seek_loader_sender, const P_Sender *recive_loader_sender) override;
    void call_plugin_save() override;
public slots:
    void timer_update();
    void timer_to_do();
private slots:
    void onBackClicked();
    void onNextClicked();
    void onPlayPauseClicked();
    void onLayoutChanged();
    void onPlaylistChanged();
    void onSeekRequested(qint64 target_ms);
    void onVolumeChanged(int v);
    void onSpeedChanged(int v);
    void onPitchChanged(int v);
    void onSearchRequested(const QString &keyword);
    void onTrackDoubleClicked(int row);
    void onCleanAllRequested();
    void onRemoveTrackRequested(int row);
    void onDeleteFileRequested(int row);
    void onOpenFileLocationRequested(int row);
    void onOpenFileLocationSettingRequested();
    void onMoveUpRequested(int row);
    void onMoveDownRequested(int row);
    void onWaitToDoRequested(int way, int ms);
    void onLyricModeChanged(int mode);
    void onSetLyricFontRequested();
    void onSetBackColorRequested();
    void onGetLyricRequested();
    void onPositionChanged(qint64 pos);
    void onStateChanged(int state);
    void onPlayerError(const QString &msg);
    void onGettingMusicChanged();
private:
    void connectMusicPlayerSignals();
    void connectUiSignals();
    void ensureDataDir();
    void loadLoaderPathsFromSettings();
    void applyLoadedData();
    void switchToTrack(int idx, bool autoPlay);
    void loadLyricForCurrentTrack();
    void updateLyricTimerState();
    void refreshLyricDisplay(qint64 pos_ms = -1);
    void updateLyricsIDByPosition(qint64 pos_ms);
    void broadcastLyric(const QString &text1, const QString &text2);
    void rebuildPlaylistModel();
    void fadeIn();
    void fadeOut(std::function<void()> onFinished);
    void applyStyle();
    void resizeCarrier();
    void disable_plugin();
    void load();
    void save();
    void color_setting();
    void font_setting();
    InformationWidget *m_pluginWidget = nullptr;
    QLabel *m_tipsWidget = nullptr;
    InformationPopup *m_popupWidget = nullptr;
    MusicPlayer *play_main = nullptr;
    MusicPlayer *m_tryPlayer = nullptr;
    P_Sender *m_update_sender = nullptr;
    QTimer *update_timer = new QTimer(this);
    QTimer *to_do_timer = new QTimer(this);
    QNetwork_Loader_Interface *m_hostNetwork = nullptr;
    QDbus_Loader_Interface *m_hostDbus = nullptr;
    QNetwork_Loader_Interface *m_netLoader = nullptr;
    QDbus_Loader_Interface *m_dbusLoader = nullptr;
    bool m_dbusEnabled = false;
    bool m_loaderAttached = false;
    bool m_fading = false;
    QVariantAnimation *m_fadeAnim = nullptr;
    qint64 m_pendingSeekMs = -1;
    qint64 m_loadedSeekMs = 0;
    qint64 m_loadedTotalMs = 0;
    int m_loadedSeekPercent = 0;
    QVector<QPair<qint64, QString> > m_lyrics;
    int lyricsID = 0;
    bool m_lyricLoaded = false;
    QColor color = Qt::black;
    QColor back_color = QColor(0, 0, 0, 10);
    QFont font;
    QFont lyric_font;
    QColor lyric_color = Qt::black;
    int m_waitWay = 0;
};
#endif
