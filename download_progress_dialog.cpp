#include "download_progress_dialog.h"
#include "core/tools/trans/trans_sender.h"

#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QCloseEvent>
#include <QFileInfo>
#include <QFile>
#include <QDir>

Download_Progress_Dialog::Download_Progress_Dialog(QWidget *parent)
    : QDialog(parent, Qt::Tool | Qt::WindowTitleHint | Qt::WindowStaysOnTopHint)
{
    setWindowModality(Qt::NonModal);

    m_status_label = new QLabel(this);
    m_time_label = new QLabel(this);
    m_cancel_button = new QPushButton(this);

    m_tick_timer = new QTimer(this);
    m_tick_timer->setInterval(1000);
    connect(m_tick_timer, &QTimer::timeout, this, &Download_Progress_Dialog::onTick);
    connect(m_cancel_button, &QPushButton::clicked, this, &Download_Progress_Dialog::onCancelClicked);

    QVBoxLayout *main_layout = new QVBoxLayout(this);
    main_layout->addWidget(m_status_label);
    main_layout->addWidget(m_time_label);
    QHBoxLayout *button_layout = new QHBoxLayout();
    button_layout->addStretch();
    button_layout->addWidget(m_cancel_button);
    main_layout->addLayout(button_layout);
    setLayout(main_layout);

    setMinimumWidth(320);
    resize(360, 120);

    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, &Download_Progress_Dialog::refreshDynamicText);
    refreshDynamicText();
}
Download_Progress_Dialog::~Download_Progress_Dialog()
{
    cleanupProcess();
}
void Download_Progress_Dialog::refreshDynamicText()
{
    setWindowTitle(tr("正在下载"));
    m_status_label->setText(tr("正在下载，请稍候..."));
    m_cancel_button->setText(tr("取消下载"));
}
void Download_Progress_Dialog::startDownload(const QUrl &url, const QString &savePath)
{
    m_save_path = savePath;
    m_finished = false;
    QDir().mkpath(QFileInfo(m_save_path).absolutePath());

    if (!m_process)
    {
        m_process = new QProcess(this);
        m_process->setProcessChannelMode(QProcess::ForwardedChannels);
        connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this, &Download_Progress_Dialog::onProcessFinished);
        connect(m_process, &QProcess::errorOccurred, this, &Download_Progress_Dialog::onProcessError);
    }
    QStringList args;
    args << url.toString() << "-O" << m_save_path;
    args << "--user-agent=Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0 Safari/537.36";
    args << "--referer=https://music.163.com/";
    m_process->start("wget", args);

    m_elapsed.start();
    m_tick_timer->start();
    onTick();
    refreshDynamicText();
    show();
    raise();
}
void Download_Progress_Dialog::onTick()
{
    qint64 total = m_elapsed.elapsed();
    int hours = int(total / 3600000);
    int minutes = int((total % 3600000) / 60000);
    int seconds = int((total % 60000) / 1000);
    m_time_label->setText(tr("已用时间: %1:%2:%3")
                          .arg(hours, 2, 10, QChar('0'))
                          .arg(minutes, 2, 10, QChar('0'))
                          .arg(seconds, 2, 10, QChar('0')));
}
void Download_Progress_Dialog::onCancelClicked()
{
    if (!m_finished)
    {
        m_finished = true;
        m_tick_timer->stop();
        if (m_process && m_process->state() != QProcess::NotRunning)
        {
            m_process->kill();
            m_process->waitForFinished(3000);
        }
        QFile::remove(m_save_path);
        emit downloadFinished(false, m_save_path, tr("用户取消下载"));
        cleanupProcess();
    }
    close();
}
void Download_Progress_Dialog::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    m_tick_timer->stop();
    if (m_finished)
    {
        return;
    }
    m_finished = true;
    bool ok = (exitStatus == QProcess::NormalExit && exitCode == 0 && verifyFile());
    if (!ok)
    {
        QFile::remove(m_save_path);
        if (exitStatus == QProcess::CrashExit)
        {
            emit downloadFinished(false, m_save_path, tr("下载进程异常退出"));
        }
        else
        {
            emit downloadFinished(false, m_save_path, tr("下载失败，可能无版权或网络异常"));
        }
    }
    else
    {
        emit downloadFinished(true, m_save_path, QString());
    }
    cleanupProcess();
    close();
}
void Download_Progress_Dialog::onProcessError(QProcess::ProcessError error)
{
    Q_UNUSED(error);
    if (m_finished)
    {
        return;
    }
    m_finished = true;
    m_tick_timer->stop();
    QFile::remove(m_save_path);
    emit downloadFinished(false, m_save_path, tr("下载进程启动失败"));
    cleanupProcess();
    close();
}
void Download_Progress_Dialog::closeEvent(QCloseEvent *event)
{
    if (!m_finished)
    {
        m_finished = true;
        m_tick_timer->stop();
        if (m_process && m_process->state() != QProcess::NotRunning)
        {
            m_process->kill();
            m_process->waitForFinished(3000);
        }
        QFile::remove(m_save_path);
        emit downloadFinished(false, m_save_path, tr("用户取消下载"));
        cleanupProcess();
    }
    event->accept();
    QDialog::closeEvent(event);
}
bool Download_Progress_Dialog::verifyFile()
{
    QFileInfo info(m_save_path);
    if (!info.exists())
    {
        return false;
    }
    if (info.size() < 10240)
    {
        return false;
    }
    return true;
}
void Download_Progress_Dialog::cleanupProcess()
{
    if (m_process)
    {
        m_process->deleteLater();
        m_process = nullptr;
    }
}
