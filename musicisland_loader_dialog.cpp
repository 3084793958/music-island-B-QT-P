#include "musicisland_loader_dialog.h"
#include "core/libraryload/global_loader.h"
#include <QDir>
#include <QSettings>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QScrollArea>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QMessageBox>
#include "core/tools/secure_settings/securesettings.h"

MusicIsland_Loader_Dialog::MusicIsland_Loader_Dialog(QWidget *parent)
    : QDialog(parent)
{
    initUI();
    loadFromSettings();
}
void MusicIsland_Loader_Dialog::initUI()
{
    setWindowTitle(tr("music-island 动态库加载设置"));
    m_pathRows = {
        {"Qt5Network", &Global_Loader::defaultPath_Qt5Network, nullptr, nullptr},
        {"libpulse", &Global_Loader::defaultPath_libpulse, nullptr, nullptr},
        {"libpulse_simple", &Global_Loader::defaultPath_libpulse_simple, nullptr, nullptr},
        {"libasound", &Global_Loader::defaultPath_libasound, nullptr, nullptr},
        {"dbus1", &Global_Loader::defaultPath_dbus1, nullptr, nullptr},
        {"X11", &Global_Loader::defaultPath_X11, nullptr, nullptr},
        {"libavformat", &Global_Loader::defaultPath_libavformat, nullptr, nullptr},
        {"libavcodec", &Global_Loader::defaultPath_libavcodec, nullptr, nullptr},
        {"libavutil", &Global_Loader::defaultPath_libavutil, nullptr, nullptr},
        {"libswscale", &Global_Loader::defaultPath_libswscale, nullptr, nullptr},
        {"libswresample", &Global_Loader::defaultPath_libswresample, nullptr, nullptr},
        {"libavfilter", &Global_Loader::defaultPath_libavfilter, nullptr, nullptr}
    };
    m_sizeRows = {
        {"QNetworkAccessManager", &Global_Loader::size_QNetworkAccessManager, nullptr, nullptr},
        {"QNetworkRequest", &Global_Loader::size_QNetworkRequest, nullptr, nullptr}
    };
    QWidget *scrollWidget = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(scrollWidget);
    QGroupBox *pathGroup = new QGroupBox(tr("库路径"), this);
    QFormLayout *pathLayout = new QFormLayout(pathGroup);
    for (auto &row : m_pathRows)
    {
        row.label = new QLabel(row.key, this);
        row.edit = new QLineEdit(*row.ptr, this);
        pathLayout->addRow(row.label, row.edit);
    }
    mainLayout->addWidget(pathGroup);
    QGroupBox *sizeGroup = new QGroupBox(tr("类大小"), this);
    QFormLayout *sizeLayout = new QFormLayout(sizeGroup);
    for (auto &row : m_sizeRows)
    {
        row.label = new QLabel(row.key, this);
        row.spin = new QSpinBox(this);
        row.spin->setRange(0, 9999);
        row.spin->setValue(static_cast<int>(*row.ptr));
        sizeLayout->addRow(row.label, row.spin);
    }
    mainLayout->addWidget(sizeGroup);
    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setWidget(scrollWidget);
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttonBox->button(QDialogButtonBox::Ok)->setText(tr("确定"));
    buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("取消"));
    connect(buttonBox, &QDialogButtonBox::accepted, this, &MusicIsland_Loader_Dialog::onAccepted);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(scrollArea);
    layout->addWidget(buttonBox);
    resize(600, 700);
}
void MusicIsland_Loader_Dialog::loadFromSettings()
{
    QSettings s(QDir::homePath() + "/.config/music-island/loader.ini", QSettings::IniFormat);
    s.setIniCodec("UTF-8");
    s.beginGroup("paths");
    for (auto &row : m_pathRows)
    {
        if (s.contains(row.key))
        {
            row.edit->setText(s.value(row.key).toString());
        }
    }
    s.endGroup();
    s.beginGroup("sizes");
    for (auto &row : m_sizeRows)
    {
        if (s.contains(row.key))
        {
            row.spin->setValue(s.value(row.key).toInt());
        }
    }
    s.endGroup();
}
void MusicIsland_Loader_Dialog::saveToSettings()
{
    QDir().mkpath(QDir::homePath() + "/.config/music-island");
    SecureSettings s(QDir::homePath() + "/.config/music-island/loader.ini");
    s.setIniCodec("UTF-8");
    s.beginGroup("paths");
    for (auto &row : m_pathRows)
    {
        s.setValue(row.key, row.edit->text());
    }
    s.endGroup();
    s.beginGroup("sizes");
    for (auto &row : m_sizeRows)
    {
        s.setValue(row.key, row.spin->value());
    }
    s.endGroup();
    s.syncSecure(true);
}
void MusicIsland_Loader_Dialog::onAccepted()
{
    for (auto &row : m_pathRows)
    {
        *row.ptr = row.edit->text();
    }
    for (auto &row : m_sizeRows)
    {
        *row.ptr = static_cast<size_t>(row.spin->value());
    }
    saveToSettings();
    QMessageBox::information(this, tr("提示"), tr("路径已保存。\n请重启 dde-dock 或重启 Easy_Desktop 生效。"));
    accept();
}
bool MusicIsland_Loader_Dialog::showDialog(QWidget *parent)
{
    MusicIsland_Loader_Dialog dlg(parent);
    return dlg.exec() == QDialog::Accepted;
}
