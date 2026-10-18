#include "informationwidget.h"
#include "xpointer_loader.h"

#include <QFileDialog>
#include <QMimeDatabase>
#include <QMimeType>
#include <QApplication>
#include <QCursor>
#include <QMovie>
#include <QFileInfo>
#include <QBoxLayout>

InformationWidget::InformationWidget(QWidget *parent)
    : QWidget(parent)
{
    m_backFrames = loadFrames(":/image/image/back.gif", 2, 15);
    m_nextFrames = loadFrames(":/image/image/next.gif", 2, 15);
    m_startFrames = loadFrames(":/image/image/start_stop.gif", 4, 23);

    setAcceptDrops(true);

    menu = new Trans_Menu(tr("菜单"), QT_TRANSLATE_NOOP("InformationWidget", "菜单"), "InformationWidget", this);
    open_music = new Trans_Action(tr("打开"), QT_TRANSLATE_NOOP("InformationWidget", "打开"), "InformationWidget", this);
    save_main = new Trans_Action(tr("存储"), QT_TRANSLATE_NOOP("InformationWidget", "存储"), "InformationWidget", this);
    load_main = new Trans_Action(tr("读取"), QT_TRANSLATE_NOOP("InformationWidget", "读取"), "InformationWidget", this);
    set_font = new Trans_Action(tr("设置字体"), QT_TRANSLATE_NOOP("InformationWidget", "设置字体"), "InformationWidget", this);
    set_color = new Trans_Action(tr("设置颜色"), QT_TRANSLATE_NOOP("InformationWidget", "设置颜色"), "InformationWidget", this);
    choose_size = new Trans_Menu(tr("设置按钮大小"), QT_TRANSLATE_NOOP("InformationWidget", "设置按钮大小"), "InformationWidget", this);
    top_panel = new Trans_Action(tr("dde-top-panel"), QT_TRANSLATE_NOOP("InformationWidget", "dde-top-panel"), "InformationWidget", this);
    dock = new Trans_Action(tr("dde-dock"), QT_TRANSLATE_NOOP("InformationWidget", "dde-dock"), "InformationWidget", this);
    pos_dock = new Trans_Menu(tr("位置"), QT_TRANSLATE_NOOP("InformationWidget", "位置"), "InformationWidget", this);
    pos_up_down = new Trans_Action(tr("上下"), QT_TRANSLATE_NOOP("InformationWidget", "上下"), "InformationWidget", this);
    pos_left_right = new Trans_Action(tr("左右"), QT_TRANSLATE_NOOP("InformationWidget", "左右"), "InformationWidget", this);

    top_panel->setIcon(QIcon(":/image/image/this.svg"));
    dock->setIcon(QIcon(":/image/image/this.svg"));
    pos_up_down->setIcon(QIcon(":/image/image/this.svg"));
    pos_left_right->setIcon(QIcon(":/image/image/this.svg"));
    top_panel->setIconVisibleInMenu(true);
    dock->setIconVisibleInMenu(false);
    pos_up_down->setIconVisibleInMenu(false);
    pos_left_right->setIconVisibleInMenu(true);

    menu->addAction(open_music);
    menu->addAction(save_main);
    menu->addAction(load_main);
    menu->addAction(set_font);
    menu->addAction(set_color);
    choose_size->addAction(top_panel);
    choose_size->addAction(dock);
    pos_dock->addAction(pos_up_down);
    pos_dock->addAction(pos_left_right);
    menu->addMenu(choose_size);
    menu->addMenu(pos_dock);

    button_back->setPixmap(m_backFrames.value(0));
    button_next->setPixmap(m_nextFrames.value(0));
    button_start_or_stop->setPixmap(m_startFrames.value(0));
    button_back->setFixedSize(15, 15);
    button_next->setFixedSize(15, 15);
    button_start_or_stop->setFixedSize(23, 23);

    the_setting_call->setPixmap(QPixmap::fromImage(*setting_call_image).scaled(23, 23));

    Layout->addWidget(button_back);
    Layout->addWidget(button_start_or_stop);
    Layout->addWidget(button_next);
    Layout->addWidget(the_setting_call);
    Layout->setMargin(0);
    Layout->setSpacing(0);
    setLayout(Layout);
    button_back->show();
    button_next->show();
    button_start_or_stop->show();

    lyric_main_1->resize(700, 45);
    lyric_main_2->resize(700, 45);
    show_name->resize(350, 45);
    lyric_main_1->setAlignment(Qt::AlignLeft);
    lyric_main_2->move(0, 45);
    lyric_main_2->setAlignment(Qt::AlignRight);
    show_name->move(0, 45);
    show_name->setAlignment(Qt::AlignLeft);
    QRect screenRect = QGuiApplication::primaryScreen()->geometry();
    lyric_show->move(screenRect.width() / 2 - 350, screenRect.height() - 175);
    lyric_show->show();

    button_timer->setInterval(30);
    connect(button_timer, &QTimer::timeout, this, &InformationWidget::timer_of_button);
    button_timer->start();
}
InformationWidget::~InformationWidget()
{
    button_timer->stop();
    if (lyric_show)
    {
        delete lyric_show;
        lyric_show = nullptr;
    }
    if (getting_music_widget)
    {
        delete getting_music_widget;
        getting_music_widget = nullptr;
    }
    if (setting_call_image)
    {
        delete setting_call_image;
        setting_call_image = nullptr;
    }
}
QVector<QPixmap> InformationWidget::loadFrames(const QString &path, int maxFrames, int size)
{
    QVector<QPixmap> frames;
    QMovie movie(path);
    for (int i = 0; i < maxFrames && movie.isValid(); ++i)
    {
        movie.jumpToFrame(i);
        QPixmap pm = movie.currentPixmap();
        if (pm.isNull())
        {
            break;
        }
        frames.append(pm.scaled(size, size, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    return frames;
}
void InformationWidget::timer_of_button()
{
    QPoint g = QCursor::pos();
    bool hBack = QRect(button_back->mapToGlobal(QPoint(0, 0)), button_back->size()).contains(g);
    bool hNext = QRect(button_next->mapToGlobal(QPoint(0, 0)), button_next->size()).contains(g);
    bool hStart = QRect(button_start_or_stop->mapToGlobal(QPoint(0, 0)), button_start_or_stop->size()).contains(g);

    button_back->setPixmap(m_backFrames.value(hBack ? 1 : 0));
    button_next->setPixmap(m_nextFrames.value(hNext ? 1 : 0));

    int idx = already_start ? (hStart ? 3 : 2) : (hStart ? 1 : 0);
    button_start_or_stop->setPixmap(m_startFrames.value(idx));

    can_popup = !(hBack || hNext || hStart);

    bool leftDown = false;
    XPointer_Loader::instance()->queryLeftButtonDown(&leftDown);
    bool popupOpen = (QApplication::activePopupWidget() != nullptr);

    if (leftDown && !m_prevLeftDown && !popupOpen)
    {
        if ((Easy_Desktop_control && mouse_in_carrier) || !Easy_Desktop_control)
        {
            if (hBack)
            {
                emit backClicked();
            }
            if (hNext)
            {
                emit nextClicked();
            }
            if (hStart && !play_files.empty())
            {
                emit playPauseClicked();
            }
        }
    }
    m_prevLeftDown = leftDown;
}
void InformationWidget::contextMenuEvent(QContextMenuEvent *event)
{
    QAction *know_what = menu->exec(mapToGlobal(event->pos()));
    if (know_what == open_music)
    {
        QList<QUrl> urls = QFileDialog::getOpenFileUrls(nullptr, tr("音乐文件"));
        QMimeDatabase db;
        bool changed = false;
        for (int i = 0; i < urls.size(); ++i)
        {
            QMimeType mime = db.mimeTypeForFile(urls.at(i).toLocalFile());
            if (mime.name().startsWith("audio/"))
            {
                play_files.append(urls.at(i).toLocalFile());
                play_files_simple.append(urls.at(i).fileName());
                changed = true;
            }
        }
        if (changed)
        {
            emit playlistChanged();
        }
    }
    else if (know_what == save_main)
    {
        emit save();
    }
    else if (know_what == load_main)
    {
        emit load();
    }
    else if (know_what == set_font)
    {
        emit font_setting();
    }
    else if (know_what == set_color)
    {
        emit color_setting();
    }
    else if (know_what == top_panel)
    {
        the_way_of_choose_type = 1;
        top_panel->setIconVisibleInMenu(true);
        dock->setIconVisibleInMenu(false);
        button_start_or_stop->setFixedSize(23, 23);
    }
    else if (know_what == dock)
    {
        the_way_of_choose_type = 2;
        top_panel->setIconVisibleInMenu(false);
        dock->setIconVisibleInMenu(true);
        button_start_or_stop->setFixedSize(20, 20);
    }
    else if (know_what == pos_up_down)
    {
        pos_up_down->setIconVisibleInMenu(true);
        pos_left_right->setIconVisibleInMenu(false);
        the_way_of_choose_pos = 1;
        Layout->setDirection(QBoxLayout::LeftToRight);
        setLayout(Layout);
        emit layoutChanged();
    }
    else if (know_what == pos_left_right)
    {
        pos_up_down->setIconVisibleInMenu(false);
        pos_left_right->setIconVisibleInMenu(true);
        the_way_of_choose_pos = 2;
        Layout->setDirection(QBoxLayout::Down);
        setLayout(Layout);
        emit layoutChanged();
    }
    else
    {
        if (menu_sender)
        {
            menu_sender->Send_Ptr(know_what);
        }
    }
}
void InformationWidget::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls())
    {
        event->accept();
    }
}
void InformationWidget::dropEvent(QDropEvent *event)
{
    if (event->mimeData()->hasUrls())
    {
        QList<QUrl> urls = event->mimeData()->urls();
        QMimeDatabase db;
        bool changed = false;
        for (int i = 0; i < urls.size(); ++i)
        {
            QMimeType mime = db.mimeTypeForFile(urls.at(i).toLocalFile());
            if (mime.name().startsWith("audio/"))
            {
                play_files.append(urls.at(i).toLocalFile());
                play_files_simple.append(urls.at(i).fileName());
                changed = true;
            }
        }
        if (changed)
        {
            emit playlistChanged();
        }
    }
}
void InformationWidget::getIsMouseInPluginCarrier(bool result)
{
    Easy_Desktop_control = true;
    mouse_in_carrier = result;
}
void InformationWidget::set_carrier_menu(QMenu *carrier_menu, P_Sender * const m_menu_sender)
{
    if (item_carrier_menu)
    {
        menu->removeAction(item_carrier_menu);
        delete item_carrier_menu;
        item_carrier_menu = nullptr;
    }
    menu_sender = m_menu_sender;
    item_carrier_menu = menu->addMenu(carrier_menu);
}
