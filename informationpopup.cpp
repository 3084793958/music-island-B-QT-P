#include "informationpopup.h"
#include "core/dialog/time_dialog.h"
#include "core/dialog/single_int_dialog.h"
#include "core/tools/trans/trans_sender.h"
#include "search_suggest_dialog.h"
#include <QInputDialog>
#include <QApplication>
#include <QMessageBox>
#include <QPalette>
#include <QLineEdit>

Media_WidgetAction_Button::Media_WidgetAction_Button(QWidget *parent)
    : QPushButton(parent)
{
    setFlat(true);
    setAttribute(Qt::WA_Hover, true);
    m_text_color = QApplication::palette().color(QPalette::ButtonText);
    m_font = QApplication::font();
}
void Media_WidgetAction_Button::setTextColor(const QColor &color)
{
    m_text_color = color;
    update();
}
void Media_WidgetAction_Button::setTextFont(const QFont &font)
{
    m_font = font;
    update();
}
void Media_WidgetAction_Button::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    QColor text_color = m_text_color;
    if (underMouse())
    {
        text_color = QApplication::palette().color(QPalette::Highlight);
    }
    painter.setPen(text_color);
    painter.setFont(m_font);
    painter.drawText(rect(), Qt::AlignCenter, text());
}
bool Media_WidgetAction_Button::event(QEvent *e)
{
    if (e->type() == QEvent::HoverEnter || e->type() == QEvent::HoverLeave)
    {
        update();
    }
    return QPushButton::event(e);
}
InformationPopup::InformationPopup(QWidget *parent)
    : QWidget(parent)
{
    name = new Trans_Label(tr("music island控制"), QT_TRANSLATE_NOOP("InformationPopup", "music island控制"), "InformationPopup", this);
    name->setAlignment(Qt::AlignCenter);
    
    setvolume = new Media_WidgetAction_Button(this);
    set_volume_main = new QSlider(Qt::Horizontal, this);
    setmusic_time = new Media_WidgetAction_Button(this);
    set_music_time_main = new QSlider(Qt::Horizontal, this);
    setmusic_speed = new Media_WidgetAction_Button(this);
    set_music_speed_main = new QSlider(Qt::Horizontal, this);
    setmusic_pitch = new Media_WidgetAction_Button(this);
    set_music_pitch_main = new QSlider(Qt::Horizontal, this);
    
    get_music_button = new Trans_PushButton(tr("下载"), QT_TRANSLATE_NOOP("InformationPopup", "下载"), "InformationPopup", this);
    get_music_button->setFixedSize(80, 30);
    get_music_text = new QLabel(this);
    show_lyric = new QLabel(this);
    show_lyric_next = new QLabel(this);

    menu = new Trans_Menu(tr("music island控制"), QT_TRANSLATE_NOOP("InformationPopup", "music island控制"), "InformationPopup", this);
    playing_way = new Trans_Menu(tr("播放方式"), QT_TRANSLATE_NOOP("InformationPopup", "播放方式"), "InformationPopup", this);
    action_all = new Trans_Action(tr("循环播放"), QT_TRANSLATE_NOOP("InformationPopup", "循环播放"), "InformationPopup", this);
    action_this = new Trans_Action(tr("单曲循环"), QT_TRANSLATE_NOOP("InformationPopup", "单曲循环"), "InformationPopup", this);
    action_random = new Trans_Action(tr("随机播放"), QT_TRANSLATE_NOOP("InformationPopup", "随机播放"), "InformationPopup", this);
    action_math_way = new Trans_Action(tr("函数播放法"), QT_TRANSLATE_NOOP("InformationPopup", "函数播放法"), "InformationPopup", this);
    action_clean = new Trans_Action(tr("清空列表"), QT_TRANSLATE_NOOP("InformationPopup", "清空列表"), "InformationPopup", this);
    lyric_way = new Trans_Menu(tr("外部歌词"), QT_TRANSLATE_NOOP("InformationPopup", "外部歌词"), "InformationPopup", this);
    lyric_show = new Trans_Action(tr("显示"), QT_TRANSLATE_NOOP("InformationPopup", "显示"), "InformationPopup", this);
    lyric_hide = new Trans_Action(tr("隐藏"), QT_TRANSLATE_NOOP("InformationPopup", "隐藏"), "InformationPopup", this);
    lyric_move = new Trans_Action(tr("躲避鼠标"), QT_TRANSLATE_NOOP("InformationPopup", "躲避鼠标"), "InformationPopup", this);
    action_set_lyric_font = new Trans_Action(tr("设置字体颜色"), QT_TRANSLATE_NOOP("InformationPopup", "设置字体颜色"), "InformationPopup", this);
    action_set_back_color = new Trans_Action(tr("设置背景颜色"), QT_TRANSLATE_NOOP("InformationPopup", "设置背景颜色"), "InformationPopup", this);
    Qlist_menu = new Trans_Menu(tr("列表菜单"), QT_TRANSLATE_NOOP("InformationPopup", "列表菜单"), "InformationPopup", this);
    move_up = new Trans_Action(tr("上移"), QT_TRANSLATE_NOOP("InformationPopup", "上移"), "InformationPopup", this);
    move_down = new Trans_Action(tr("下移"), QT_TRANSLATE_NOOP("InformationPopup", "下移"), "InformationPopup", this);
    move_out = new Trans_Action(tr("移出列表"), QT_TRANSLATE_NOOP("InformationPopup", "移出列表"), "InformationPopup", this);
    del_file = new Trans_Action(tr("删除文件"), QT_TRANSLATE_NOOP("InformationPopup", "删除文件"), "InformationPopup", this);
    open_file_location = new Trans_Action(tr("打开文件所在位置"), QT_TRANSLATE_NOOP("InformationPopup", "打开文件所在位置"), "InformationPopup", this);
    get_lyric = new Trans_Action(tr("配置歌词"), QT_TRANSLATE_NOOP("InformationPopup", "配置歌词"), "InformationPopup", this);
    wait_to_do = new Trans_Menu(tr("等待执行"), QT_TRANSLATE_NOOP("InformationPopup", "等待执行"), "InformationPopup", this);
    wait_to_play = new Trans_Action(tr("播放"), QT_TRANSLATE_NOOP("InformationPopup", "播放"), "InformationPopup", this);
    wait_to_pause = new Trans_Action(tr("暂停"), QT_TRANSLATE_NOOP("InformationPopup", "暂停"), "InformationPopup", this);
    wait_to_stop = new Trans_Action(tr("停止"), QT_TRANSLATE_NOOP("InformationPopup", "停止"), "InformationPopup", this);
    clean_all_wait = new Trans_Action(tr("清除执行"), QT_TRANSLATE_NOOP("InformationPopup", "清除执行"), "InformationPopup", this);
    m_loaderSettingAction = new Trans_Action(tr("动态库加载设置"), QT_TRANSLATE_NOOP("InformationPopup", "动态库加载设置"), "InformationPopup", this);
    m_openLocationSettingAction = new Trans_Action(tr("打开文件所在位置设置"), QT_TRANSLATE_NOOP("InformationPopup", "打开文件所在位置设置"), "InformationPopup", this);
    m_transSettingAction = new Trans_Action(tr("翻译文件设置"), QT_TRANSLATE_NOOP("InformationPopup", "翻译文件设置"), "InformationPopup", this);

    action_all->setIcon(QIcon(":/image/image/this.svg"));
    action_this->setIcon(QIcon(":/image/image/this.svg"));
    action_random->setIcon(QIcon(":/image/image/this.svg"));
    action_math_way->setIcon(QIcon(":/image/image/this.svg"));
    lyric_show->setIcon(QIcon(":/image/image/this.svg"));
    lyric_hide->setIcon(QIcon(":/image/image/this.svg"));
    lyric_move->setIcon(QIcon(":/image/image/this.svg"));
    action_all->setIconVisibleInMenu(true);
    action_this->setIconVisibleInMenu(false);
    action_random->setIconVisibleInMenu(false);
    action_math_way->setIconVisibleInMenu(false);
    lyric_show->setIconVisibleInMenu(false);
    lyric_hide->setIconVisibleInMenu(true);
    lyric_move->setIconVisibleInMenu(false);

    playing_way->addAction(action_all);
    playing_way->addAction(action_this);
    playing_way->addAction(action_random);
    playing_way->addAction(action_math_way);
    lyric_way->addAction(lyric_show);
    lyric_way->addAction(lyric_hide);
    lyric_way->addAction(lyric_move);
    lyric_way->addAction(action_set_lyric_font);
    lyric_way->addAction(action_set_back_color);
    menu->addMenu(playing_way);
    menu->addAction(action_clean);
    menu->addMenu(lyric_way);
    Qlist_menu->addAction(move_up);
    Qlist_menu->addAction(move_down);
    Qlist_menu->addAction(move_out);
    Qlist_menu->addAction(del_file);
    Qlist_menu->addAction(open_file_location);
    Qlist_menu->addAction(get_lyric);
    wait_to_do->addAction(wait_to_play);
    wait_to_do->addAction(wait_to_pause);
    wait_to_do->addAction(wait_to_stop);
    wait_to_do->addAction(clean_all_wait);
    menu->addMenu(wait_to_do);
    menu->addAction(m_loaderSettingAction);
    menu->addAction(m_openLocationSettingAction);
    menu->addAction(m_transSettingAction);

    show_music = new QListView(this);
    show_music->viewport()->installEventFilter(this);

    set_volume_main->setMinimum(0);
    set_volume_main->setMaximum(300);
    set_volume_main->setSingleStep(10);
    set_volume_main->setValue(100);
    set_volume_main->setTickPosition(QSlider::TicksBelow);
    set_volume_main->setTickInterval(10);
    connect(set_volume_main, &QSlider::valueChanged, this, &InformationPopup::qslider_doing);

    set_music_time_main->setMinimum(0);
    set_music_time_main->setMaximum(100);
    set_music_time_main->setSingleStep(10);
    set_music_time_main->setValue(0);
    set_music_time_main->setTickPosition(QSlider::TicksBelow);
    set_music_time_main->setTickInterval(10);
    connect(set_music_time_main, &QSlider::valueChanged, this, &InformationPopup::music_value_doing);
    connect(set_music_time_main, &QSlider::sliderPressed, this, [this]() { m_positionChanging = true; });
    connect(set_music_time_main, &QSlider::sliderReleased, this, [this]() {
        m_positionChanging = false;
        if (m_updating || m_cachedDuration <= 0) return;
        qint64 targetMs = qint64(set_music_time_main->value()) * m_cachedDuration / 100;
        emit seekRequested(targetMs);
    });

    set_music_speed_main->setMinimum(10);
    set_music_speed_main->setMaximum(300);
    set_music_speed_main->setSingleStep(10);
    set_music_speed_main->setValue(100);
    set_music_speed_main->setTickPosition(QSlider::TicksBelow);
    set_music_speed_main->setTickInterval(10);
    connect(set_music_speed_main, &QSlider::valueChanged, this, &InformationPopup::music_value_speed);

    set_music_pitch_main->setMinimum(10);
    set_music_pitch_main->setMaximum(300);
    set_music_pitch_main->setSingleStep(10);
    set_music_pitch_main->setValue(100);
    set_music_pitch_main->setTickPosition(QSlider::TicksBelow);
    set_music_pitch_main->setTickInterval(10);
    connect(set_music_pitch_main, &QSlider::valueChanged, this, &InformationPopup::music_value_pitch);

    connect(get_music_button, &QPushButton::clicked, this, &InformationPopup::get_music_on);
    connect(setvolume, &QPushButton::clicked, this, &InformationPopup::on_volume_clicked);
    connect(setmusic_time, &QPushButton::clicked, this, &InformationPopup::on_time_clicked);
    connect(setmusic_speed, &QPushButton::clicked, this, &InformationPopup::on_speed_clicked);
    connect(setmusic_pitch, &QPushButton::clicked, this, &InformationPopup::on_pitch_clicked);
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, &InformationPopup::refreshDynamicText);

    // 纯 Layout
    setvolume->setFixedWidth(60);
    set_volume_main->setMinimumWidth(120);
    set_music_time_main->setMinimumWidth(120);
    set_music_speed_main->setMinimumWidth(120);
    set_music_pitch_main->setMinimumWidth(120);
    setmusic_time->setFixedWidth(60);
    setmusic_speed->setFixedWidth(60);
    setmusic_pitch->setFixedWidth(60);

    QWidget *leftPanel = new QWidget(this);
    QVBoxLayout *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);

    leftLayout->addWidget(name);

    QHBoxLayout *volLayout = new QHBoxLayout();
    volLayout->addWidget(setvolume);
    volLayout->addWidget(set_volume_main);
    leftLayout->addLayout(volLayout);

    QHBoxLayout *timeLayout = new QHBoxLayout();
    timeLayout->addWidget(setmusic_time);
    timeLayout->addWidget(set_music_time_main);
    leftLayout->addLayout(timeLayout);

    QHBoxLayout *speedLayout = new QHBoxLayout();
    speedLayout->addWidget(setmusic_speed);
    speedLayout->addWidget(set_music_speed_main);
    leftLayout->addLayout(speedLayout);

    QHBoxLayout *pitchLayout = new QHBoxLayout();
    pitchLayout->addWidget(setmusic_pitch);
    pitchLayout->addWidget(set_music_pitch_main);
    leftLayout->addLayout(pitchLayout);

    leftLayout->addStretch();

    QHBoxLayout *topLayout = new QHBoxLayout();
    topLayout->addWidget(leftPanel, 1);
    topLayout->addWidget(show_music, 2);

    QHBoxLayout *searchLayout = new QHBoxLayout();
    searchLayout->addWidget(get_music_button);
    searchLayout->addWidget(get_music_text);

    QHBoxLayout *lyricLayout = new QHBoxLayout();
    lyricLayout->addWidget(show_lyric);
    lyricLayout->addWidget(show_lyric_next);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(5, 5, 5, 5);
    mainLayout->addLayout(topLayout, 1);
    mainLayout->addLayout(searchLayout);
    mainLayout->addLayout(lyricLayout);

    resize(675, 350); // 调整高度
    refreshDynamicText();
}
InformationPopup::~InformationPopup()
{}
void InformationPopup::refreshDynamicText()
{
    setvolume->setText(tr("设置音量\n%1%").arg(set_volume_main->value()));
    setmusic_time->setText(tr("进度条\n%1:%2:%3").arg(h).arg(m).arg(s));
    setmusic_speed->setText(tr("速度\n%1%").arg(set_music_speed_main->value()));
    setmusic_pitch->setText(tr("音调\n%1%").arg(set_music_pitch_main->value()));
}
void InformationPopup::qslider_doing(int value)
{
    setvolume->setText(tr("设置音量\n%1%").arg(value));
    if (!m_updating)
    {
        emit volumeChanged(value);
    }
}
void InformationPopup::music_value_doing(int value)
{
    Q_UNUSED(value);
}
void InformationPopup::music_value_speed(int value)
{
    setmusic_speed->setText(tr("速度\n%1%").arg(value));
    if (!m_updating)
    {
        emit speedChanged(value);
    }
}
void InformationPopup::music_value_pitch(int value)
{
    setmusic_pitch->setText(tr("音调\n%1%").arg(value));
    if (!m_updating)
    {
        emit pitchChanged(value);
    }
}
void InformationPopup::on_volume_clicked()
{
    int cur = set_volume_main->value();
    Single_Int_Dialog::showDialog(nullptr,
        {"设置音量", "设置音量", "音量 (0~300):", staticMetaObject.className()},
        {tr("设置音量"), tr("设置音量"), tr("音量 (0~300):")},
        {0, cur, 10, 300},
        [this](int v)
        {
            set_volume_main->setValue(v);
        },
        nullptr);
}
void InformationPopup::on_time_clicked()
{
    qint64 maxMs = (m_cachedDuration > 0) ? qMin(m_cachedDuration, qint64(3599999)) : qint64(3599999);
    qint64 currentMs = qMin(m_cachedPosition, maxMs);
    Time_Dialog::showDialog(nullptr,
        {"设置进度", "设置进度条", "设置进度:", staticMetaObject.className()},
        {tr("设置进度"), tr("设置进度条"), tr("设置进度:")},
        {0, currentMs, maxMs},
        [this](qint64 ms)
        {
            if (ms < 0)
            {
                ms = 0;
            }
            if (m_cachedDuration > 0 && ms > m_cachedDuration)
            {
                ms = m_cachedDuration;
            }
            emit seekRequested(ms);
        },
        nullptr);
}
void InformationPopup::on_speed_clicked()
{
    int cur = set_music_speed_main->value();
    Single_Int_Dialog::showDialog(nullptr,
        {"设置速度", "设置速度", "速度 (10~300):", staticMetaObject.className()},
        {tr("设置速度"), tr("设置速度"), tr("速度 (10~300):")},
        {10, cur, 10, 300},
        [this](int v)
        {
            set_music_speed_main->setValue(v);
        },
        nullptr);
}
void InformationPopup::on_pitch_clicked()
{
    int cur = set_music_pitch_main->value();
    Single_Int_Dialog::showDialog(nullptr,
        {"设置音调", "设置音调", "音调 (10~300):", staticMetaObject.className()},
        {tr("设置音调"), tr("设置音调"), tr("音调 (10~300):")},
        {10, cur, 10, 300},
        [this](int v)
        {
            set_music_pitch_main->setValue(v);
        },
        nullptr);
}
void InformationPopup::get_music_on()
{
    if (!m_searchDialog)
    {
        m_searchDialog = new Search_Suggest_Dialog(this);
        connect(m_searchDialog, &Search_Suggest_Dialog::searchConfirmed, this, [this](const QString &text)
        {
            if (text.isEmpty())
            {
                return;
            }
            get_music_text->setText(text);
            emit searchRequested(text);
        });
    }
    m_searchDialog->setKeyword(get_music_text->text());
    QPoint buttonPos = get_music_button->mapToGlobal(QPoint(0, get_music_button->height()));
    m_searchDialog->move(buttonPos);
    m_searchDialog->show();
    m_searchDialog->raise();
    m_searchDialog->activateWindow();
}
void InformationPopup::contextMenuEvent(QContextMenuEvent *event)
{
    bool onLeft = (event->pos().x() < width() / 3);
    if (onLeft)
    {
        QAction *know_what = menu->exec(mapToGlobal(event->pos()));
        if (know_what == action_clean)
        {
            QMessageBox MBox;
            MBox.setWindowTitle(tr("是否清空"));
            MBox.setText(tr("是否清空"));
            QPushButton *disagreeButton = MBox.addButton(tr("否"), QMessageBox::RejectRole);
            QPushButton *agreeButton = MBox.addButton(tr("是"), QMessageBox::AcceptRole);
            MBox.exec();
            if (MBox.clickedButton() == agreeButton)
            {
                emit cleanAllRequested();
            }
            Q_UNUSED(disagreeButton);
        }
        else if (know_what == action_all)
        {
            action_all->setIconVisibleInMenu(true);
            action_this->setIconVisibleInMenu(false);
            action_random->setIconVisibleInMenu(false);
            action_math_way->setIconVisibleInMenu(false);
            the_way_of_playing = 1;
        }
        else if (know_what == action_this)
        {
            action_all->setIconVisibleInMenu(false);
            action_this->setIconVisibleInMenu(true);
            action_random->setIconVisibleInMenu(false);
            action_math_way->setIconVisibleInMenu(false);
            the_way_of_playing = 2;
        }
        else if (know_what == action_random)
        {
            action_all->setIconVisibleInMenu(false);
            action_this->setIconVisibleInMenu(false);
            action_random->setIconVisibleInMenu(true);
            action_math_way->setIconVisibleInMenu(false);
            the_way_of_playing = 3;
        }
        else if (know_what == action_math_way)
        {
            bool ok = false;
            int newP = QInputDialog::getInt(nullptr, tr("获取"), tr("获取p,y=(p/q)x^n+b (x为当前,y为目标)"), p, -2147483647, 2147483647, 1, &ok);
            if (!ok) return;
            int newQ = QInputDialog::getInt(nullptr, tr("获取"), tr("获取q,y=(p/q)x^n+b (x为当前,y为目标)"), q, -2147483647, 2147483647, 1, &ok);
            if (!ok) return;
            int newN = QInputDialog::getInt(nullptr, tr("获取"), tr("获取n,y=(p/q)x^n+b (x为当前,y为目标)"), n, -2147483647, 2147483647, 1, &ok);
            if (!ok) return;
            int newB = QInputDialog::getInt(nullptr, tr("获取"), tr("获取b,y=(p/q)x^n+b (x为当前,y为目标)"), b, -2147483647, 2147483647, 1, &ok);
            if (!ok) return;
            p = newP;
            q = (newQ == 0) ? 1 : newQ;
            n = newN;
            b = newB;
            action_all->setIconVisibleInMenu(false);
            action_this->setIconVisibleInMenu(false);
            action_random->setIconVisibleInMenu(false);
            action_math_way->setIconVisibleInMenu(true);
            the_way_of_playing = 4;
        }
        else if (know_what == lyric_show)
        {
            lyric_show->setIconVisibleInMenu(true);
            lyric_hide->setIconVisibleInMenu(false);
            lyric_move->setIconVisibleInMenu(false);
            the_way_of_lyric = 1;
            emit lyricModeChanged(1);
        }
        else if (know_what == lyric_hide)
        {
            lyric_show->setIconVisibleInMenu(false);
            lyric_hide->setIconVisibleInMenu(true);
            lyric_move->setIconVisibleInMenu(false);
            the_way_of_lyric = 2;
            emit lyricModeChanged(2);
        }
        else if (know_what == lyric_move)
        {
            lyric_show->setIconVisibleInMenu(false);
            lyric_hide->setIconVisibleInMenu(false);
            lyric_move->setIconVisibleInMenu(true);
            the_way_of_lyric = 3;
            emit lyricModeChanged(3);
        }
        else if (know_what == action_set_lyric_font)
        {
            emit setLyricFontRequested();
        }
        else if (know_what == action_set_back_color)
        {
            emit setBackColorRequested();
        }
        else if (know_what == wait_to_play || know_what == wait_to_pause || know_what == wait_to_stop)
        {
            int way = (know_what == wait_to_play) ? 1 : ((know_what == wait_to_pause) ? 2 : 3);
            bool ok = false;
            int ms = QInputDialog::getInt(nullptr, tr("获取"), tr("获取等待时间(ms,1000ms=1s,int,>0)"), 1000, 1, 2147483647, 1, &ok);
            if (!ok) return;
            emit waitToDoRequested(way, ms);
        }
        else if (know_what == clean_all_wait)
        {
            emit waitToDoRequested(4, 0);
        }
        else if (know_what == m_loaderSettingAction)
        {
            emit loaderSettingRequested();
        }
        else if (know_what == m_openLocationSettingAction)
        {
            emit openLocationSettingRequested();
        }
        else if (know_what == m_transSettingAction)
        {
            emit transSettingRequested();
        }
        else
        {
            if (menu_sender)
            {
                menu_sender->Send_Ptr(know_what);
            }
        }
    }
    else
    {
        QAction *know_what = Qlist_menu->exec(mapToGlobal(event->pos()));
        int row = show_music->currentIndex().row();
        if (know_what == move_up)
        {
            emit moveUpRequested(row);
        }
        else if (know_what == move_down)
        {
            emit moveDownRequested(row);
        }
        else if (know_what == move_out)
        {
            QMessageBox MBox;
            MBox.setWindowTitle(tr("是否移除"));
            MBox.setText(tr("是否移除"));
            QPushButton *disagreeButton = MBox.addButton(tr("否"), QMessageBox::RejectRole);
            QPushButton *agreeButton = MBox.addButton(tr("是"), QMessageBox::AcceptRole);
            MBox.exec();
            if (MBox.clickedButton() == agreeButton)
            {
                emit removeTrackRequested(row);
            }
            Q_UNUSED(disagreeButton);
        }
        else if (know_what == del_file)
        {
            QMessageBox MBox;
            MBox.setWindowTitle(tr("是否删除"));
            MBox.setText(tr("是否删除"));
            QPushButton *disagreeButton = MBox.addButton(tr("否"), QMessageBox::RejectRole);
            QPushButton *agreeButton = MBox.addButton(tr("是"), QMessageBox::AcceptRole);
            MBox.exec();
            if (MBox.clickedButton() == agreeButton)
            {
                emit deleteFileRequested(row);
            }
            Q_UNUSED(disagreeButton);
        }
        else if (know_what == open_file_location)
        {
            emit openFileLocationRequested(row);
        }
        else if (know_what == get_lyric)
        {
            emit getLyricRequested();
        }
        else
        {
            if (menu_sender)
            {
                menu_sender->Send_Ptr(know_what);
            }
        }
    }
}
bool InformationPopup::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == show_music->viewport())
    {
        if (event->type() == QEvent::MouseButtonDblClick)
        {
            if (show_music->selectionModel()->hasSelection())
            {
                int row = show_music->currentIndex().row();
                emit trackDoubleClicked(row);
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}
void InformationPopup::set_carrier_menu(QMenu *carrier_menu, P_Sender * const m_menu_sender)
{
    if (popup_carrier_menu)
    {
        menu->removeAction(popup_carrier_menu);
        delete popup_carrier_menu;
        popup_carrier_menu = nullptr;
    }
    menu_sender = m_menu_sender;
    popup_carrier_menu = menu->addMenu(carrier_menu);
}
