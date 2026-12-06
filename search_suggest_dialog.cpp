#include "search_suggest_dialog.h"
#include "core/nostylecontrol/no_style_combobox.h"
#include "core/libraryload/qnetwork_loader.h"
#include "interfaces/loader/qnetwork_loader_interface.h"
#include "platform_netease.h"
#include "musicplatform.h"
#include "core/tools/trans/trans_sender.h"
#include <QVBoxLayout>
#include <QLineEdit>
#include <QPointer>
#include <QEvent>
#include <QApplication>
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QColor>

static const int kSearchDialogRadius = 8;
static const int kSearchDialogMargin = 8;

Search_Suggest_Dialog::Search_Suggest_Dialog(QWidget *parent)
    : QDialog(parent, Qt::Tool | Qt::WindowStaysOnTopHint)
{
    setWindowModality(Qt::NonModal);
    setAttribute(Qt::WA_TranslucentBackground);
    m_combo = new No_Style_ComboBox(this);
    m_combo->setEditable(true);
    m_combo->setInsertPolicy(QComboBox::NoInsert);
    m_combo->setMinimumWidth(300);
    m_suggestTimer = new QTimer(this);
    m_suggestTimer->setSingleShot(true);
    m_suggestTimer->setInterval(5000);
    connect(m_suggestTimer, &QTimer::timeout, this, &Search_Suggest_Dialog::onSuggestTimeout);
    connect(m_combo->lineEdit(), &QLineEdit::textChanged, this, &Search_Suggest_Dialog::onTextChanged);
    connect(m_combo, QOverload<int>::of(&QComboBox::activated), this, &Search_Suggest_Dialog::onActivated);
    connect(m_combo->lineEdit(), &QLineEdit::returnPressed, this, [this]()
    {
        QString keyword = m_combo->currentText().trimmed();
        if (!keyword.isEmpty())
        {
            emit searchConfirmed(keyword);
        }
        hide();
    });
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(kSearchDialogMargin, kSearchDialogMargin, kSearchDialogMargin, kSearchDialogMargin);
    layout->addWidget(m_combo);
    setLayout(layout);
    resize(320, m_combo->sizeHint().height() + kSearchDialogMargin * 2);
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, &Search_Suggest_Dialog::refreshDynamicText);
    refreshDynamicText();
}
Search_Suggest_Dialog::~Search_Suggest_Dialog()
{
    if (m_suggestTimer->isActive())
    {
        m_suggestTimer->stop();
    }
}
void Search_Suggest_Dialog::setKeyword(const QString &keyword)
{
    m_suggestTimer->stop();
    m_searchedOnce = false;
    m_lastKeyword.clear();
    m_combo->lineEdit()->blockSignals(true);
    m_combo->setEditText(keyword);
    m_combo->lineEdit()->blockSignals(false);
    m_combo->lineEdit()->setFocus();
    m_combo->lineEdit()->selectAll();
}
QNetwork_Loader_Interface *Search_Suggest_Dialog::netLoader()
{
    return QNetwork_Loader::instance();
}
MusicPlatform *Search_Suggest_Dialog::currentPlatform()
{
    return NetEasePlatform::instance();
}
void Search_Suggest_Dialog::refreshDynamicText()
{
    m_combo->lineEdit()->setPlaceholderText(tr("输入音乐名称..."));
}
void Search_Suggest_Dialog::changeEvent(QEvent *event)
{
    QDialog::changeEvent(event);
    if (event->type() == QEvent::ActivationChange && !isActiveWindow())
    {
        if (QApplication::activePopupWidget())
        {
            return;
        }
        hide();
    }
}
void Search_Suggest_Dialog::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QPainterPath path;
    path.addRoundedRect(QRectF(rect()), kSearchDialogRadius, kSearchDialogRadius);
    QColor bg = palette().color(QPalette::Window);
    if (!bg.isValid())
    {
        bg = QColor(255, 255, 255);
    }
    painter.fillPath(path, bg);
}
void Search_Suggest_Dialog::onTextChanged(const QString &text)
{
    Q_UNUSED(text);
    m_searchedOnce = false;
    m_suggestTimer->start();
}
void Search_Suggest_Dialog::onSuggestTimeout()
{
    QString keyword = m_combo->lineEdit()->text().trimmed();
    if (keyword.isEmpty())
    {
        return;
    }
    if (m_searchedOnce && keyword == m_lastKeyword)
    {
        return;
    }
    requestSuggest(keyword);
}
void Search_Suggest_Dialog::requestSuggest(const QString &keyword)
{
    QNetwork_Loader_Interface *net = netLoader();
    if (!net || !net->isLoaded())
    {
        return;
    }
    MusicPlatform *platform = currentPlatform();
    if (!platform)
    {
        return;
    }
    QUrl url = platform->searchUrl(keyword, 0);
    m_lastKeyword = keyword;
    m_searchedOnce = true;
    QPointer<Search_Suggest_Dialog> safeThis(this);
    net->get(url, [safeThis, platform](const QByteArray &data, const QString &errorString)
    {
        if (!safeThis)
        {
            return;
        }
        if (!errorString.isEmpty())
        {
            return;
        }
        QList<MusicTrack> tracks = platform->parseSearch(data, 0);
        QString typed = safeThis->m_combo->lineEdit()->text();
        safeThis->m_combo->lineEdit()->blockSignals(true);
        safeThis->m_combo->clear();
        int count = tracks.size() > 10 ? 10 : tracks.size();
        for (int i = 0; i < count; ++i)
        {
            safeThis->m_combo->addItem(tracks[i].displayText);
        }
        safeThis->m_combo->setEditText(typed);
        safeThis->m_combo->lineEdit()->blockSignals(false);
        if (count > 0)
        {
            QTimer::singleShot(0, safeThis, [safeThis]()
            {
                if (safeThis && safeThis->isVisible())
                {
                    safeThis->m_combo->showPopup();
                }
            });
        }
    });
}
void Search_Suggest_Dialog::onActivated(int index)
{
    if (index < 0)
    {
        return;
    }
    QString keyword = m_combo->itemText(index);
    if (keyword.isEmpty())
    {
        return;
    }
    m_combo->lineEdit()->blockSignals(true);
    m_combo->setEditText(keyword);
    m_combo->lineEdit()->blockSignals(false);
    emit searchConfirmed(keyword);
    hide();
}
