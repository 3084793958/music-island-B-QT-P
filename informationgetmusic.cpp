#include "informationgetmusic.h"
#include "core/dialog/time_dialog.h"
#include "core/dialog/single_int_dialog.h"
#include "informationpopup.h"
#include "musicplayer.h"
#include "platform_netease.h"
#include "core/libraryload/qnetwork_loader.h"
#include "interfaces/loader/qnetwork_loader_interface.h"
#include "core/tools/trans/trans_sender.h"
#include "download_progress_dialog.h"

InformationGetmusic::InformationGetmusic(QWidget *parent)
    : QWidget(parent)
{
    m_platforms << NetEasePlatform::instance();
    m_currentPlatform = m_platforms.first();

    name = new QLabel(tr("music island试听"), this);
    name->setAlignment(Qt::AlignCenter);
    setvolume = new Media_WidgetAction_Button(this);
    set_volume_main = new QSlider(Qt::Horizontal, this);
    setmusic_time = new Media_WidgetAction_Button(this);
    set_music_time_main = new QSlider(Qt::Horizontal, this);
    setmusic_speed = new Media_WidgetAction_Button(this);
    set_music_speed_main = new QSlider(Qt::Horizontal, this);
    setmusic_pitch = new Media_WidgetAction_Button(this);
    set_music_pitch_main = new QSlider(Qt::Horizontal, this);
    try_to_listen_button_play = new QPushButton(tr("播放"), this);
    try_to_listen_button_pause = new QPushButton(tr("暂停"), this);
    show_reply_music = new QListView(this);
    get_it_button = new QPushButton(tr("选中"), this);
    do_not_get_button = new QPushButton(tr("取消"), this);
    up_page = new QPushButton(tr("上"), this);
    down_page = new QPushButton(tr("下"), this);
    only_music = new QPushButton(tr("仅音乐"), this);
    only_lyric = new QPushButton(tr("配置歌词"), this);

    setWindowFlag(Qt::WindowCloseButtonHint);
    setWindowTitle(tr("music-island试听"));

    set_volume_main->setMinimum(0);
    set_volume_main->setMaximum(300);
    set_volume_main->setSingleStep(10);
    set_volume_main->setValue(100);
    set_volume_main->setTickPosition(QSlider::TicksBelow);
    set_volume_main->setTickInterval(10);
    connect(set_volume_main, &QSlider::valueChanged, this, &InformationGetmusic::qslider_doing);

    set_music_time_main->setMinimum(0);
    set_music_time_main->setMaximum(100);
    set_music_time_main->setSingleStep(10);
    set_music_time_main->setValue(0);
    set_music_time_main->setTickPosition(QSlider::TicksBelow);
    set_music_time_main->setTickInterval(10);
    connect(set_music_time_main, &QSlider::valueChanged, this, &InformationGetmusic::music_value_doing);

    set_music_speed_main->setMinimum(10);
    set_music_speed_main->setMaximum(300);
    set_music_speed_main->setSingleStep(10);
    set_music_speed_main->setValue(100);
    set_music_speed_main->setTickPosition(QSlider::TicksBelow);
    set_music_speed_main->setTickInterval(10);
    connect(set_music_speed_main, &QSlider::valueChanged, this, &InformationGetmusic::music_value_speed);

    set_music_pitch_main->setMinimum(10);
    set_music_pitch_main->setMaximum(300);
    set_music_pitch_main->setSingleStep(10);
    set_music_pitch_main->setValue(100);
    set_music_pitch_main->setTickPosition(QSlider::TicksBelow);
    set_music_pitch_main->setTickInterval(10);
    connect(set_music_pitch_main, &QSlider::valueChanged, this, &InformationGetmusic::music_value_pitch);

    // 绑定点击事件
    connect(setvolume, &QPushButton::clicked, this, [this](){
        Single_Int_Dialog::showDialog(nullptr, {"设置音量","设置音量","音量 (0~300):", ""}, {tr("设置音量"),tr("设置音量"),tr("音量 (0~300):")}, {0, set_volume_main->value(), 10, 300}, [this](int v){ set_volume_main->setValue(v); }, nullptr);
    });
    connect(setmusic_time, &QPushButton::clicked, this, [this](){
        Time_Dialog::showDialog(nullptr, {"设置进度","设置进度条","设置进度:", ""}, {tr("设置进度"),tr("设置进度条"),tr("设置进度:")}, {0, m_tryPlayer ? m_tryPlayer->position() : 0, m_tryPlayer ? m_tryPlayer->duration() : 3599999}, [this](qint64 ms){ if(m_tryPlayer) m_tryPlayer->setPosition(ms); }, nullptr);
    });
    connect(setmusic_speed, &QPushButton::clicked, this, [this](){
        Single_Int_Dialog::showDialog(nullptr, {"设置速度","设置速度","速度 (10~300):", ""}, {tr("设置速度"),tr("设置速度"),tr("速度 (10~300):")}, {10, set_music_speed_main->value(), 10, 300}, [this](int v){ set_music_speed_main->setValue(v); }, nullptr);
    });
    connect(setmusic_pitch, &QPushButton::clicked, this, [this](){
        Single_Int_Dialog::showDialog(nullptr, {"设置音调","设置音调","音调 (10~300):", ""}, {tr("设置音调"),tr("设置音调"),tr("音调 (10~300):")}, {10, set_music_pitch_main->value(), 10, 300}, [this](int v){ set_music_pitch_main->setValue(v); }, nullptr);
    });

    connect(try_to_listen_button_play, &QPushButton::clicked, this, &InformationGetmusic::try_to_listen_button_play_click);
    connect(try_to_listen_button_pause, &QPushButton::clicked, this, &InformationGetmusic::try_to_listen_button_pause_click);
    connect(get_it_button, &QPushButton::clicked, this, &InformationGetmusic::get_it_button_click);
    connect(do_not_get_button, &QPushButton::clicked, this, &InformationGetmusic::do_not_get_button_click);
    connect(up_page, &QPushButton::clicked, this, &InformationGetmusic::up_page_button_click);
    connect(down_page, &QPushButton::clicked, this, &InformationGetmusic::down_page_button_click);
    connect(only_music, &QPushButton::clicked, this, &InformationGetmusic::only_music_click);
    connect(only_lyric, &QPushButton::clicked, this, &InformationGetmusic::only_lyric_click);

    button_timer->setInterval(30);
    connect(button_timer, &QTimer::timeout, this, &InformationGetmusic::timer_of_button);
    button_timer->start();

    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, &InformationGetmusic::refreshDynamicText);

    // 纯 Layout 布局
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
    topLayout->addWidget(show_reply_music, 2);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->addWidget(try_to_listen_button_play);
    btnLayout->addWidget(try_to_listen_button_pause);
    btnLayout->addWidget(up_page);
    btnLayout->addWidget(down_page);
    btnLayout->addWidget(get_it_button);
    btnLayout->addWidget(do_not_get_button);
    btnLayout->addWidget(only_music);
    btnLayout->addWidget(only_lyric);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(5, 5, 5, 5);
    mainLayout->addLayout(topLayout, 1);
    mainLayout->addLayout(btnLayout);

    show_reply_music->setAlternatingRowColors(true);
    resize(675, 350);

    refreshDynamicText(); // 关键：初始化标签文字
}
InformationGetmusic::~InformationGetmusic()
{
    button_timer->stop();
    if (m_fadeAnim)
    {
        m_fadeAnim->stop();
        delete m_fadeAnim;
        m_fadeAnim = nullptr;
    }
}
void InformationGetmusic::attachLoaders(QNetwork_Loader_Interface *net, MusicPlayer *tryPlayer)
{
    m_netLoader = net;
    m_tryPlayer = tryPlayer;
}
QNetwork_Loader_Interface *InformationGetmusic::netLoader()
{
    if (m_netLoader)
    {
        return m_netLoader;
    }
    return QNetwork_Loader::instance();
}
MusicPlatform *InformationGetmusic::currentPlatform()
{
    return m_currentPlatform;
}

void InformationGetmusic::refreshDynamicText()
{
    setWindowTitle(tr("music-island试听"));
    name->setText(tr("music island试听"));
    setvolume->setText(tr("设置音量\n%1%").arg(set_volume_main->value()));
    setmusic_time->setText(tr("进度条\n%1:%2:%3").arg(h).arg(m).arg(s));
    setmusic_speed->setText(tr("速度\n%1%").arg(set_music_speed_main->value()));
    setmusic_pitch->setText(tr("音调\n%1%").arg(set_music_pitch_main->value()));
    try_to_listen_button_play->setText(tr("播放"));
    try_to_listen_button_pause->setText(tr("暂停"));
    get_it_button->setText(tr("选中"));
    do_not_get_button->setText(tr("取消"));
    up_page->setText(tr("上"));
    down_page->setText(tr("下"));
    only_music->setText(tr("仅音乐"));
    only_lyric->setText(tr("配置歌词"));
}
void InformationGetmusic::qslider_doing(int value)
{
    setvolume->setText(tr("设置音量\n%1%").arg(value));
    if (m_tryPlayer && m_tryPlayer->isAttached() && !m_fading)
    {
        m_tryPlayer->setVolume(value);
    }
}
void InformationGetmusic::music_value_doing(int value)
{
    if (HS_time_moving)
    {
        return;
    }
    if (!m_tryPlayer || !m_tryPlayer->isAttached())
    {
        return;
    }
    qint64 dur = m_tryPlayer->duration();
    if (dur <= 0)
    {
        return;
    }
    m_tryPlayer->setPosition(dur * value / 100);
}
void InformationGetmusic::music_value_speed(int value)
{
    setmusic_speed->setText(tr("速度\n%1%").arg(value));
    if (m_tryPlayer && m_tryPlayer->isAttached())
    {
        m_tryPlayer->setPlaybackRate(qreal(value) / 100.0);
    }
}

void InformationGetmusic::music_value_pitch(int value)
{
    setmusic_pitch->setText(tr("音调\n%1%").arg(value));
    if (m_tryPlayer && m_tryPlayer->isAttached())
    {
        m_tryPlayer->setPitch(qreal(value) / 100.0);
    }
}

void InformationGetmusic::timer_of_button()
{
    if (!m_tryPlayer || !m_tryPlayer->isAttached())
    {
        return;
    }
    HS_time_moving = true;
    qint64 dur = m_tryPlayer->duration();
    if (dur > 0)
    {
        set_music_time_main->setValue(int(m_tryPlayer->position() * 100 / dur));
    }
    else
    {
        set_music_time_main->setValue(0);
    }
    HS_time_moving = false;
    time = int(m_tryPlayer->position() / 1000);
    h = time / 3600;
    m = (time - h * 3600) / 60;
    s = time - h * 3600 - m * 60;
    setmusic_time->setText(tr("进度条\n%1:%2:%3").arg(h).arg(m).arg(s));
    if (isHidden())
    {
        m_tryPlayer->stop();
        page = 0;
    }
}
void InformationGetmusic::fade_in()
{
    if (!m_tryPlayer || !m_tryPlayer->isAttached())
    {
        return;
    }
    if (m_fadeAnim)
    {
        m_fadeAnim->stop();
        m_fadeAnim->deleteLater();
        m_fadeAnim = nullptr;
    }
    m_fadeAnim = new QVariantAnimation(this);
    m_fadeAnim->setDuration(400);
    m_fadeAnim->setStartValue(0);
    m_fadeAnim->setEndValue(set_volume_main->value());
    m_fading = true;
    connect(m_fadeAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v)
    {
        if (m_tryPlayer && m_tryPlayer->isAttached())
        {
            m_tryPlayer->setVolume(v.toInt());
        }
    });
    connect(m_fadeAnim, &QVariantAnimation::finished, this, [this]()
    {
        m_fading = false;
        m_fadeAnim->deleteLater();
        m_fadeAnim = nullptr;
    });
    m_fadeAnim->start();
}
void InformationGetmusic::fade_out(std::function<void()> onFinished)
{
    if (!m_tryPlayer || !m_tryPlayer->isAttached())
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
        m_fadeAnim->deleteLater();
        m_fadeAnim = nullptr;
    }
    m_fadeAnim = new QVariantAnimation(this);
    m_fadeAnim->setDuration(400);
    m_fadeAnim->setStartValue(m_tryPlayer->volume());
    m_fadeAnim->setEndValue(0);
    m_fading = true;
    connect(m_fadeAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v)
    {
        if (m_tryPlayer && m_tryPlayer->isAttached())
        {
            m_tryPlayer->setVolume(v.toInt());
        }
    });
    connect(m_fadeAnim, &QVariantAnimation::finished, this, [this, onFinished]()
    {
        m_fading = false;
        m_fadeAnim->deleteLater();
        m_fadeAnim = nullptr;
        if (onFinished)
        {
            onFinished();
        }
    });
    m_fadeAnim->start();
}
void InformationGetmusic::do_search(const QString &keyword)
{
    if (keyword.isEmpty())
    {
        return;
    }
    QNetwork_Loader_Interface *net = netLoader();
    if (!net || !net->isLoaded())
    {
        QMessageBox::warning(this, tr("错误"), tr("network loader 不可用"));
        return;
    }
    s_music_name = keyword;
    QUrl url = m_currentPlatform->searchUrl(keyword, page);
    int currentPage = page;
    QPointer<InformationGetmusic> safeThis(this);
    net->get(url, [safeThis, currentPage](const QByteArray &data, const QString &err)
    {
        if (!safeThis) return;
        if (!err.isEmpty())
        {
            QMessageBox::information(safeThis, tr("非法字符"), err);
            return;
        }
        safeThis->parse_search_result(data, currentPage);
    });
}
void InformationGetmusic::parse_search_result(const QByteArray &data, int page)
{
    Q_UNUSED(page);
    doing_getting = true;
    show();
    m_currentTryRow = -1;
    m_tracks = m_currentPlatform->parseSearch(data, page);
    QStringList items;
    for (const MusicTrack &t : m_tracks)
    {
        items << t.displayText;
    }
    if (items.isEmpty())
    {
        items << QString::number(page);
    }
    listmodel->setStringList(items);
    show_reply_music->setModel(listmodel);
    show_reply_music->setEditTriggers(QListView::NoEditTriggers);
    show_reply_music->setSpacing(0);
    if (!m_tracks.isEmpty())
    {
        show_reply_music->setCurrentIndex(listmodel->index(0));
    }
}
void InformationGetmusic::try_to_listen_button_play_click()
{
    if (show_reply_music->currentIndex().row() == -1)
    {
        return;
    }
    int row = show_reply_music->currentIndex().row();
    if (row < 0 || row >= m_tracks.size())
    {
        return;
    }
    if (!m_tryPlayer || !m_tryPlayer->isAttached())
    {
        QMessageBox::warning(this, tr("错误"), tr("播放器不可用"));
        return;
    }
    // 同一首且已装载媒体：暂停后继续播放，不重新 setMedia（否则会回到开头）
    if (m_currentTryRow == row && m_tryPlayer->hasMedia())
    {
        if (m_tryPlayer->state() == MusicPlayer::PausedState)
        {
            // 已播放到结尾：从头重播，同样不重新 setMedia
            if (m_tryPlayer->mediaStatus() == MusicPlayer::EndOfMedia)
            {
                m_tryPlayer->setPosition(0);
            }
            fade_in();
            m_tryPlayer->play();
            return;
        }
        if (m_tryPlayer->state() == MusicPlayer::PlayingState)
        {
            fade_in();
            m_tryPlayer->play();
            return;
        }
    }
    // 不同曲目或尚未装载：重新装载并从头播放
    m_currentTryRow = row;
    m_tryPlayer->stop();
    m_tryPlayer->setMedia(m_tracks[row].downloadEntry);
    fade_in();
    m_tryPlayer->play();
}
void InformationGetmusic::try_to_listen_button_pause_click()
{
    fade_out([this]()
    {
        if (m_tryPlayer && m_tryPlayer->isAttached())
        {
            m_tryPlayer->pause();
        }
    });
}
void InformationGetmusic::get_it_button_click()
{
    if (show_reply_music->currentIndex().row() == -1)
    {
        return;
    }
    int row = show_reply_music->currentIndex().row();
    if (row < 0 || row >= m_tracks.size())
    {
        return;
    }
    get_music_way = 0;
    do_get_lyric_for_track(m_tracks[row]);
}
void InformationGetmusic::do_not_get_button_click()
{
    doing_getting = false;
    close();
}
void InformationGetmusic::up_page_button_click()
{
    if (page <= 0)
    {
        return;
    }
    page--;
    do_search(s_music_name);
}
void InformationGetmusic::down_page_button_click()
{
    page++;
    do_search(s_music_name);
}
void InformationGetmusic::only_music_click()
{
    if (show_reply_music->currentIndex().row() == -1)
    {
        return;
    }
    int row = show_reply_music->currentIndex().row();
    if (row < 0 || row >= m_tracks.size())
    {
        return;
    }
    get_music_way = 1;
    do_get_lyric_for_track(m_tracks[row]);
}
void InformationGetmusic::only_lyric_click()
{
    if (show_reply_music->currentIndex().row() == -1)
    {
        return;
    }
    int row = show_reply_music->currentIndex().row();
    if (row < 0 || row >= m_tracks.size())
    {
        return;
    }
    get_music_way = 2;
    do_get_lyric_for_track(m_tracks[row]);
}
void InformationGetmusic::do_get_lyric_for_track(const MusicTrack &track)
{
    QNetwork_Loader_Interface *net = netLoader();
    if (!net || !net->isLoaded())
    {
        QMessageBox::warning(this, tr("错误"), tr("network loader 不可用"));
        reset_state();
        return;
    }
    if (!m_currentPlatform->supportsLyric())
    {
        if (get_music_way == 2)
        {
            QMessageBox::warning(this, tr("错误"), tr("当前平台不支持歌词"));
            reset_state();
            return;
        }
        download_music_then_finalize(track, QString());
        return;
    }
    QUrl url = m_currentPlatform->lyricUrl(track);
    QPointer<InformationGetmusic> safeThis(this);
    net->get(url, [safeThis, track](const QByteArray &data, const QString &err)
    {
        if (!safeThis) return;
        if (!err.isEmpty())
        {
            QMessageBox::warning(safeThis, tr("歌词获取失败"), err);
            safeThis->reset_state();
            return;
        }
        safeThis->on_lyric_fetched(track, data);
    });
}
void InformationGetmusic::on_lyric_fetched(const MusicTrack &track, const QByteArray &data)
{
    QString lyricText = m_currentPlatform->parseLyric(data);
    if (get_music_way == 2)
    {
        finalize_download(track, lyricText, QString());
    }
    else
    {
        download_music_then_finalize(track, lyricText);
    }
}
void InformationGetmusic::download_music_then_finalize(const MusicTrack &track, const QString &lyricText)
{
    QUrl entry = m_currentPlatform->downloadEntryUrl(track);
    if (!entry.isValid())
    {
        QMessageBox::warning(this, tr("错误"), tr("下载 URL 无效"));
        reset_state();
        return;
    }
    QString savePath = QDir::homePath() + "/.local/lib/music-island-c++p/music_downloads/" + track.fileName + ".mp3";
    QDir().mkpath(QFileInfo(savePath).absolutePath());

    if (m_download_dialog)
    {
        m_download_dialog->deleteLater();
        m_download_dialog = nullptr;
    }
    m_download_dialog = new Download_Progress_Dialog(this);
    connect(m_download_dialog, &Download_Progress_Dialog::downloadFinished,
            this, [this, track, lyricText](bool success, const QString &path, const QString &errorString)
    {
        if (m_download_dialog)
        {
            m_download_dialog->deleteLater();
            m_download_dialog = nullptr;
        }
        if (!success)
        {
            QMessageBox::warning(this, tr("下载失败"), errorString);
            reset_state();
            return;
        }
        finalize_download(track, lyricText, path);
    });
    connect(m_download_dialog, &QObject::destroyed, this, [this]()
    {
        m_download_dialog = nullptr;
    });
    m_download_dialog->startDownload(entry, savePath);
}

void InformationGetmusic::finalize_download(const MusicTrack &track, const QString &lyricText, const QString &savePath)
{
    if (!lyricText.isEmpty() && m_currentPlatform->supportsLyric())
    {
        QString lrcPath;
        if (get_music_way == 2 && !m_lyricTargetPath.isEmpty())
        {
            lrcPath = m_lyricTargetPath;
        }
        else
        {
            lrcPath = savePath;
            int idx = lrcPath.lastIndexOf(".");
            if (idx >= 0)
            {
                lrcPath.truncate(idx);
            }
            lrcPath.append(".lrc");
        }
        QDir().mkpath(QFileInfo(lrcPath).absolutePath());
        QFile f(lrcPath);
        if (f.open(QIODevice::WriteOnly))
        {
            f.write(lyricText.toUtf8());
            f.close();
        }
    }
    if (!savePath.isEmpty() && get_music_way != 2)
    {
        launch_file_name = track.fileName;
        launch_file_name_all = savePath;
        emit musicDownloaded(launch_file_name_all, launch_file_name);
    }
    QMessageBox::information(nullptr, tr("搞定"), tr("pass!"));
    hide();
    reset_state();
}
void InformationGetmusic::reset_state()
{
    doing_getting = false;
    get_music_way = 0;
    m_lyricTargetPath.clear();
    can_get_music_to_list = false;
    m_currentTryRow = -1;
}
