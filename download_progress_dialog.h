#ifndef DOWNLOAD_PROGRESS_DIALOG_H
#define DOWNLOAD_PROGRESS_DIALOG_H

#include <QDialog>
#include <QUrl>
#include <QTimer>
#include <QProcess>
#include <QElapsedTimer>

class QLabel;
class QCloseEvent;
class QPushButton;

class Download_Progress_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit Download_Progress_Dialog(QWidget *parent = nullptr);
    ~Download_Progress_Dialog() override;

    void startDownload(const QUrl &url, const QString &savePath);

signals:
    void downloadFinished(bool success, const QString &savePath, const QString &errorString);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onTick();
    void onCancelClicked();
    void onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onProcessError(QProcess::ProcessError error);
    void refreshDynamicText();

private:
    void cleanupProcess();
    bool verifyFile();

    QLabel *m_status_label = nullptr;
    QLabel *m_time_label = nullptr;
    QPushButton *m_cancel_button = nullptr;
    QProcess *m_process = nullptr;
    QTimer *m_tick_timer = nullptr;
    QElapsedTimer m_elapsed;
    QString m_save_path;
    bool m_finished = false;
};

#endif // DOWNLOAD_PROGRESS_DIALOG_H