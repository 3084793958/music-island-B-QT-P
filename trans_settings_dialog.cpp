#include "trans_settings_dialog.h"
#include "core/tools/trans/trans_sender.h"
#include "core/tools/trans/trans_action.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDir>
#include <QFileInfo>
#include <QFileDialog>
#include <QTranslator>
#include <QApplication>
#include <QCoreApplication>
#include <QSettings>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QUrl>
#include <QStringList>
#include <QList>
#include "core/tools/secure_settings/securesettings.h"

Trans_Settings_Dialog::Trans_Settings_Dialog(QWidget *parent)
    : QDialog(parent)
{
    initUI();
    refreshList();
    refreshDynamicText();
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, &Trans_Settings_Dialog::refreshDynamicText);
}
void Trans_Settings_Dialog::showDialog(QWidget *parent)
{
    Trans_Settings_Dialog dlg(parent);
    dlg.exec();
}
void Trans_Settings_Dialog::initUI()
{
    setWindowFlag(Qt::WindowStaysOnTopHint, false);
    setAcceptDrops(true);
    resize(420, 340);

    m_titleLabel = new QLabel(this);
    m_listWidget = new QListWidget(this);
    m_listWidget->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_listWidget->setAcceptDrops(false);

    m_browseBtn = new QPushButton(this);
    m_removeBtn = new QPushButton(this);
    m_applyBtn = new QPushButton(this);
    m_closeBtn = new QPushButton(this);

    connect(m_browseBtn, &QPushButton::clicked, this, &Trans_Settings_Dialog::onBrowseClicked);
    connect(m_removeBtn, &QPushButton::clicked, this, &Trans_Settings_Dialog::onRemoveClicked);
    connect(m_applyBtn, &QPushButton::clicked, this, &Trans_Settings_Dialog::onApplyClicked);
    connect(m_closeBtn, &QPushButton::clicked, this, &QDialog::reject);

    QHBoxLayout *btnLay = new QHBoxLayout();
    btnLay->addWidget(m_browseBtn);
    btnLay->addWidget(m_removeBtn);
    btnLay->addStretch();
    btnLay->addWidget(m_applyBtn);
    btnLay->addWidget(m_closeBtn);

    QVBoxLayout *mainLay = new QVBoxLayout(this);
    mainLay->addWidget(m_titleLabel);
    mainLay->addWidget(m_listWidget, 1);
    mainLay->addLayout(btnLay);
    setLayout(mainLay);
}
void Trans_Settings_Dialog::refreshDynamicText()
{
    setWindowTitle(tr("翻译文件设置"));
    m_titleLabel->setText(tr("请选择要加载的翻译文件 (.qm)，可直接拖入文件："));
    m_browseBtn->setText(tr("加载外部文件..."));
    m_removeBtn->setText(tr("移除"));
    m_applyBtn->setText(tr("应用"));
    m_closeBtn->setText(tr("关闭"));
}
void Trans_Settings_Dialog::refreshList()
{
    m_listWidget->clear();

    QSettings settings(QDir::homePath() + "/.config/music-island/loader.ini", QSettings::IniFormat);
    settings.setIniCodec("UTF-8");
    settings.beginGroup("trans");
    QStringList qmFiles = settings.value("qm_files").toStringList();
    settings.endGroup();

    for (const QString &path : qmFiles)
    {
        if (QFileInfo::exists(path))
        {
            addFileToList(path);
        }
    }
    if (m_listWidget->count() == 0)
    {
        QListWidgetItem *item = new QListWidgetItem(tr("未发现翻译文件"));
        item->setFlags(item->flags() & ~Qt::ItemIsSelectable);
        m_listWidget->addItem(item);
    }
    else
    {
        m_listWidget->setCurrentRow(0);
    }
}
void Trans_Settings_Dialog::addFileToList(const QString &path)
{
    for (int i = 0; i < m_listWidget->count(); ++i)
    {
        QListWidgetItem *exist = m_listWidget->item(i);
        if (exist->data(Qt::UserRole).toString() == path)
        {
            return;
        }
        if (exist->data(Qt::UserRole).toString().isEmpty())
        {
            delete m_listWidget->takeItem(i);
            --i;
        }
    }
    QListWidgetItem *item = new QListWidgetItem(QFileInfo(path).fileName());
    item->setData(Qt::UserRole, path);
    item->setToolTip(path);
    m_listWidget->addItem(item);
    m_listWidget->setCurrentItem(item);
}
void Trans_Settings_Dialog::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls())
    {
        event->acceptProposedAction();
    }
}
void Trans_Settings_Dialog::dropEvent(QDropEvent *event)
{
    const QList<QUrl> urls = event->mimeData()->urls();
    bool added = false;
    for (const QUrl &url : urls)
    {
        QString path = url.toLocalFile();
        if (path.isEmpty() || !path.endsWith(".qm", Qt::CaseInsensitive))
        {
            continue;
        }
        if (!QFileInfo::exists(path))
        {
            continue;
        }
        addFileToList(path);
        added = true;
    }
    if (added)
    {
        event->acceptProposedAction();
    }
}
void Trans_Settings_Dialog::onBrowseClicked()
{
    QStringList paths = QFileDialog::getOpenFileNames(
        this, tr("选择翻译文件 (.qm)"), QString(), tr("Qt翻译文件 (*.qm)"));
    for (const QString &path : paths)
    {
        if (!path.isEmpty())
        {
            addFileToList(path);
        }
    }
}
void Trans_Settings_Dialog::onRemoveClicked()
{
    const QList<QListWidgetItem *> items = m_listWidget->selectedItems();
    for (QListWidgetItem *item : items)
    {
        if (item->data(Qt::UserRole).toString().isEmpty())
        {
            continue;
        }
        delete m_listWidget->takeItem(m_listWidget->row(item));
    }
    if (m_listWidget->count() == 0)
    {
        QListWidgetItem *item = new QListWidgetItem(tr("未发现翻译文件"));
        item->setFlags(item->flags() & ~Qt::ItemIsSelectable);
        m_listWidget->addItem(item);
    }
}
void Trans_Settings_Dialog::onApplyClicked()
{
    static QList<QTranslator *> s_translators;
    for (QTranslator *t : s_translators)
    {
        QCoreApplication::removeTranslator(t);
        delete t;
    }
    s_translators.clear();

    QStringList qmFiles;
    for (int i = 0; i < m_listWidget->count(); ++i)
    {
        QString path = m_listWidget->item(i)->data(Qt::UserRole).toString();
        if (path.isEmpty() || !QFileInfo::exists(path))
        {
            continue;
        }
        QTranslator *t = new QTranslator();
        if (t->load(path))
        {
            QCoreApplication::installTranslator(t);
            s_translators.append(t);
            qmFiles << path;
        }
        else
        {
            delete t;
        }
    }

    SecureSettings settings(QDir::homePath() + "/.config/music-island/loader.ini");
    settings.setIniCodec("UTF-8");
    settings.beginGroup("trans");
    settings.setValue("qm_files", qmFiles);
    settings.endGroup();
    settings.syncSecure(true);

    Trans_Sender::Trans_All();
    refreshDynamicText();
}
