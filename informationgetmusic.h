#ifndef INFORMATIONGETMUSIC_H
#define INFORMATIONGETMUSIC_H

#include <QtWidgets>
#include <functional>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include "musicplatform.h"
#include "media_widgetaction_button.h"

class QNetwork_Loader_Interface;
class MusicPlayer;
class Download_Progress_Dialog;

class InformationGetmusic : public QWidget
{
    Q_OBJECT
public:
    explicit InformationGetmusic(QWidget *parent = nullptr);
    ~InformationGetmusic() override;

    void attachLoaders(QNetwork_Loader_Interface *net, MusicPlayer *tryPlayer);

    bool can_get_music_to_list = false;
    QString launch_file_name;
    QString launch_file_name_all;
    bool doing_getting = false;
    int get_music_way = 0;
    QString m_lyricTargetPath;
    QList<MusicTrack> m_tracks;

    QLabel *name = nullptr;
    Media_WidgetAction_Button *setvolume = nullptr;
    QSlider *set_volume_main = nullptr;
    Media_WidgetAction_Button *setmusic_time = nullptr;
    QSlider *set_music_time_main = nullptr;
    Media_WidgetAction_Button *setmusic_speed = nullptr;
    Media_WidgetAction_Button *setmusic_pitch = nullptr;
    QSlider *set_music_speed_main = nullptr;
    QSlider *set_music_pitch_main = nullptr;
    QPushButton *try_to_listen_button_play = nullptr;
    QPushButton *try_to_listen_button_pause = nullptr;
    QListView *show_reply_music = nullptr;
    QPushButton *get_it_button = nullptr;
    QPushButton *do_not_get_button = nullptr;
    QPushButton *up_page = nullptr;
    QPushButton *down_page = nullptr;
    QPushButton *only_music = nullptr;
    QPushButton *only_lyric = nullptr;
    QStringListModel *listmodel = new QStringListModel(this);
    QTimer *button_timer = new QTimer(this);
    Download_Progress_Dialog *m_download_dialog = nullptr;

    int page = 0;
    QString s_music_name;
    int time = 0;
    int h = 0;
    int m = 0;
    int s = 0;
    bool HS_time_moving = false;

signals:
    void musicDownloaded(const QString &filePath, const QString &fileName);

public slots:
    void timer_of_button();
    void qslider_doing(int value);
    void music_value_doing(int value);
    void music_value_speed(int value);
    void music_value_pitch(int value);
    void try_to_listen_button_play_click();
    void try_to_listen_button_pause_click();
    void get_it_button_click();
    void do_not_get_button_click();
    void up_page_button_click();
    void down_page_button_click();
    void only_music_click();
    void only_lyric_click();
    void refreshDynamicText();

public:
    void do_search(const QString &keyword);

private:
    void parse_search_result(const QByteArray &data, int page);
    void on_lyric_fetched(const MusicTrack &track, const QByteArray &data);
    void download_music_then_finalize(const MusicTrack &track, const QString &lyricText);
    void finalize_download(const MusicTrack &track, const QString &lyricText, const QString &savePath);
    void do_get_lyric_for_track(const MusicTrack &track);
    void fade_in();
    void fade_out(std::function<void()> onFinished);
    void reset_state();
    QNetwork_Loader_Interface *netLoader();
    MusicPlatform *currentPlatform();

    QNetwork_Loader_Interface *m_netLoader = nullptr;
    MusicPlayer *m_tryPlayer = nullptr;
    int m_currentTryRow = -1;
    QList<MusicPlatform *> m_platforms;
    MusicPlatform *m_currentPlatform = nullptr;
    bool m_fading = false;
    QVariantAnimation *m_fadeAnim = nullptr;
};

#endif
