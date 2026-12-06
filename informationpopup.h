#ifndef INFORMATIONPOPUP_H
#define INFORMATIONPOPUP_H

#include <QWidget>
#include <QLabel>
#include <QSlider>
#include <QPushButton>
#include <QMenu>
#include <QAction>
#include <QContextMenuEvent>
#include <QListView>
#include <QStringListModel>
#include <QColor>
#include <QFont>
#include <QPainter>
#include <QVBoxLayout>
#include <QHBoxLayout>

#include "interfaces/dde-dock/v1.2.3/pluginsiteminterface.h"
#include "core/tools/trans/trans_action.h"
#include "media_widgetaction_button.h"
class Search_Suggest_Dialog;



class InformationPopup : public QWidget
{
    Q_OBJECT
public:
    explicit InformationPopup(QWidget *parent = nullptr);
    ~InformationPopup() override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

    Trans_Label *name = nullptr;
    Media_WidgetAction_Button *setvolume = nullptr;
    QSlider *set_volume_main = nullptr;
    Media_WidgetAction_Button *setmusic_time = nullptr;
    QSlider *set_music_time_main = nullptr;
    Media_WidgetAction_Button *setmusic_speed = nullptr;
    QSlider *set_music_speed_main = nullptr;
    Media_WidgetAction_Button *setmusic_pitch = nullptr;
    QSlider *set_music_pitch_main = nullptr;
    Trans_PushButton *get_music_button = nullptr;
    QLabel *get_music_text = nullptr;
    QLabel *show_lyric = nullptr;
    QLabel *show_lyric_next = nullptr;

    Trans_Menu *menu = nullptr;
    Trans_Menu *playing_way = nullptr;
    Trans_Action *action_all = nullptr;
    Trans_Action *action_this = nullptr;
    Trans_Action *action_random = nullptr;
    Trans_Action *action_math_way = nullptr;
    Trans_Action *action_clean = nullptr;
    Trans_Menu *lyric_way = nullptr;
    Trans_Action *lyric_show = nullptr;
    Trans_Action *lyric_hide = nullptr;
    Trans_Action *lyric_move = nullptr;
    Trans_Action *action_set_lyric_font = nullptr;
    Trans_Action *action_set_back_color = nullptr;
    Trans_Menu *Qlist_menu = nullptr;
    Trans_Action *move_up = nullptr;
    Trans_Action *move_down = nullptr;
    Trans_Action *move_out = nullptr;
    Trans_Action *del_file = nullptr;
    Trans_Action *open_file_location = nullptr;
    Trans_Action *get_lyric = nullptr;
    Trans_Menu *wait_to_do = nullptr;
    Trans_Action *wait_to_play = nullptr;
    Trans_Action *wait_to_pause = nullptr;
    Trans_Action *wait_to_stop = nullptr;
    Trans_Action *clean_all_wait = nullptr;
    Trans_Action *m_loaderSettingAction = nullptr;
    Trans_Action *m_openLocationSettingAction = nullptr;
    Trans_Action *m_transSettingAction = nullptr;
    Search_Suggest_Dialog *m_searchDialog = nullptr;

    QListView *show_music = nullptr;
    QStringListModel *listmodel = new QStringListModel(this);

    QString now_music_name;
    int now_playing = 0;
    int the_way_of_playing = 1;
    int the_way_of_lyric = 2;
    int size_x_this = 500;
    int p = 1;
    int q = 1;
    int n = 1;
    int b = 0;
    int h = 0;
    int m = 0;
    int s = 0;

    qint64 m_cachedPosition = 0;
    qint64 m_cachedDuration = 0;
    bool m_positionChanging = false;
    bool m_updating = false;

    QAction *popup_carrier_menu = nullptr;
    P_Sender *menu_sender = nullptr;
    void set_carrier_menu(QMenu *carrier_menu, P_Sender * const m_menu_sender);

signals:
    void seekRequested(qint64 target_ms);
    void volumeChanged(int v);
    void speedChanged(int v);
    void pitchChanged(int v);
    void searchRequested(const QString &keyword);
    void trackDoubleClicked(int row);
    void cleanAllRequested();
    void removeTrackRequested(int row);
    void deleteFileRequested(int row);
    void openFileLocationRequested(int row);
    void moveUpRequested(int row);
    void moveDownRequested(int row);
    void waitToDoRequested(int way, int ms);
    void lyricModeChanged(int mode);
    void setLyricFontRequested();
    void setBackColorRequested();
    void getLyricRequested();
    void loaderSettingRequested();
    void openLocationSettingRequested();
    void transSettingRequested();

public slots:
    void qslider_doing(int value);
    void music_value_doing(int value);
    void music_value_speed(int value);
    void music_value_pitch(int value);
    void get_music_on();
    void refreshDynamicText();

private slots:
    void on_volume_clicked();
    void on_time_clicked();
    void on_speed_clicked();
    void on_pitch_clicked();
};

#endif
