#ifndef INFORMATIONWIDGET_H
#define INFORMATIONWIDGET_H

#include <QWidget>
#include <QTimer>
#include <QLabel>
#include <QHBoxLayout>
#include <QMenu>
#include <QAction>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMouseEvent>
#include <QVector>
#include <QPixmap>
#include <QImage>
#include <QStringList>

#include "interfaces/dde-dock/v1.2.3/pluginsiteminterface.h"
#include "core/tools/trans/trans_action.h"
#include "informationlyric.h"
#include "informationgetmusic.h"

class InformationWidget : public QWidget
{
    Q_OBJECT
public:
    explicit InformationWidget(QWidget *parent = nullptr);
    ~InformationWidget() override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

    QTimer *button_timer = new QTimer(this);
    QHBoxLayout *Layout = new QHBoxLayout(this);
    QLabel *button_back = new QLabel(this);
    QLabel *button_next = new QLabel(this);
    QLabel *button_start_or_stop = new QLabel(this);
    QLabel *the_setting_call = new QLabel(this);
    QImage *setting_call_image = new QImage(":/image/image/icon.png");

    InformationLyric *lyric_show = new InformationLyric;
    InformationGetmusic *getting_music_widget = new InformationGetmusic;

    Trans_Menu *menu = nullptr;
    Trans_Action *open_music = nullptr;
    Trans_Action *save_main = nullptr;
    Trans_Action *load_main = nullptr;
    Trans_Action *set_font = nullptr;
    Trans_Action *set_color = nullptr;
    Trans_Menu *choose_size = nullptr;
    Trans_Action *top_panel = nullptr;
    Trans_Action *dock = nullptr;
    Trans_Menu *pos_dock = nullptr;
    Trans_Action *pos_up_down = nullptr;
    Trans_Action *pos_left_right = nullptr;

    QStringList play_files;
    QStringList play_files_simple;
    bool already_start = false;
    bool can_popup = true;
    int the_way_of_choose_type = 1;
    int the_way_of_choose_pos = 1;

    QLabel *lyric_main_1 = new QLabel(lyric_show);
    QLabel *lyric_main_2 = new QLabel(lyric_show);
    QLabel *show_name = new QLabel(lyric_show);

    QAction *item_carrier_menu = nullptr;
    void getIsMouseInPluginCarrier(bool result);
    bool Easy_Desktop_control = false;
    bool mouse_in_carrier = false;
    P_Sender *menu_sender = nullptr;
    void set_carrier_menu(QMenu *carrier_menu, P_Sender * const m_menu_sender);

signals:
    void load();
    void save();
    void font_setting();
    void color_setting();
    void backClicked();
    void nextClicked();
    void playPauseClicked();
    void layoutChanged();
    void playlistChanged();

public slots:
    void timer_of_button();

private:
    static QVector<QPixmap> loadFrames(const QString &path, int maxFrames, int size);
    QVector<QPixmap> m_backFrames;
    QVector<QPixmap> m_nextFrames;
    QVector<QPixmap> m_startFrames;
    bool m_prevLeftDown = false;
};

#endif
