#include "time_dialog.h"

#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QTime>
#include <QCoreApplication>
#include <QSignalBlocker>
#include <QtMath>


namespace
{
    const qint64 kMaxMs = 3599999; // 59:59.999
}

QString Time_Dialog::formatMs(qint64 ms)
{
    qint64 total_seconds = ms / 1000;
    qint64 millis = ms % 1000;
    qint64 m = total_seconds / 60;
    qint64 s = total_seconds % 60;
    return QString("%1:%2.%3")
        .arg(m, 2, 10, QChar('0'))
        .arg(s, 2, 10, QChar('0'))
        .arg(millis, 3, 10, QChar('0'));
}
Time_Dialog::Time_Dialog(QWidget *parent, raw_stringlist m_save_raw, raw_stringlist m_args1)
    : QDialog(parent)
    ,save_raw(m_save_raw)
    ,args1(m_args1)
{
    initUI();
}
void Time_Dialog::initUI()
{
    QFormLayout *formLayout = new QFormLayout;

    m_modeCombo = new No_Style_ComboBox;
    {
        QSignalBlocker blocker(m_modeCombo);
        m_modeCombo->addItem(QString());
        m_modeCombo->addItem(QString());
    }
    m_modeLabel = new QLabel;
    formLayout->addRow(m_modeLabel, m_modeCombo);

    m_secondsSpin = new QDoubleSpinBox;
    m_secondsSpin->setDecimals(3);
    m_secondsSpin->setRange(0.0, kMaxMs / 1000.0);
    m_secondsSpin->setSingleStep(0.1);
    m_secondsSpin->setSuffix(QStringLiteral("s"));

    m_timeEdit = new QTimeEdit;
    m_timeEdit->setDisplayFormat("mm:ss.zzz");

    m_inputStack = new QStackedWidget;
    m_inputStack->addWidget(m_secondsSpin);
    m_inputStack->addWidget(m_timeEdit);

    m_xLabel = new QLabel;
    formLayout->addRow(m_xLabel, m_inputStack);

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    QVBoxLayout *mainLayout = new QVBoxLayout;
    text_label = new QLabel;
    m_maxLabel = new QLabel;
    mainLayout->addWidget(text_label);
    mainLayout->addWidget(m_maxLabel);
    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(buttonBox);
    setLayout(mainLayout);

    connect(m_modeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &Time_Dialog::onModeChanged);
    connect(m_secondsSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, [this](double v)
    {
        if (!m_syncing)
        {
            m_internalMs = static_cast<qint64>(qRound64(v * 1000.0));
        }
    });
    connect(m_timeEdit, &QTimeEdit::timeChanged,
            this, [this](const QTime &t)
    {
        if (!m_syncing)
        {
            m_internalMs = static_cast<qint64>(QTime(0, 0, 0, 0).msecsTo(t));
        }
    });

    translateUI();
    onModeChanged(m_modeCombo->currentIndex());
}
void Time_Dialog::translateUI()
{
    QByteArray ctxData = save_raw.object_name.isEmpty() ? QByteArray("Time_Dialog") : save_raw.object_name.toUtf8();

    QString title_str = QCoreApplication::translate(ctxData, save_raw.title.toUtf8());
    if (!args1.title.isEmpty())
    {
        title_str = title_str.arg(args1.title);
    }
    setWindowTitle(title_str);

    if (text_label)
    {
        QString text_str = QCoreApplication::translate(ctxData, save_raw.text.toUtf8());
        if (!args1.text.isEmpty())
        {
            text_str = text_str.arg(args1.text);
        }
        text_label->setText(text_str);
    }

    if (m_xLabel)
    {
        QString x_str = QCoreApplication::translate(ctxData, save_raw.x_str.toUtf8());
        if (!args1.x_str.isEmpty())
        {
            x_str = x_str.arg(args1.x_str);
        }
        m_xLabel->setText(x_str);
    }

    if (m_maxLabel)
    {
        m_maxLabel->setText(tr("允许设置的最大时间: %1").arg(formatMs(m_maxMs)));
    }

    if (m_modeLabel)
    {
        m_modeLabel->setText(tr("设置模式:"));
    }

    if (m_modeCombo)
    {
        QSignalBlocker blocker(m_modeCombo);
        m_modeCombo->setItemText(0, tr("秒.毫秒"));
        m_modeCombo->setItemText(1, tr("分:秒.毫秒"));
    }

    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox *>();
    if (buttonBox)
    {
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Ok))
        {
            btn->setText(tr("确定"));
        }
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Cancel))
        {
            btn->setText(tr("取消"));
        }
    }
}
void Time_Dialog::onModeChanged(int index)
{
    if (m_inputStack == nullptr)
    {
        return;
    }
    m_syncing = true;
    qint64 ms = m_internalMs;
    ms = qBound(static_cast<qint64>(0), ms, m_maxMs);
    if (index == 0)
    {
        // 秒.毫秒
        m_inputStack->setCurrentWidget(m_secondsSpin);
        double sec = ms / 1000.0;
        sec = qBound(m_secondsSpin->minimum(), sec, m_secondsSpin->maximum());
        m_secondsSpin->setValue(sec);
        m_internalMs = static_cast<qint64>(qRound64(sec * 1000.0));
    }
    else
    {
        // 分:秒.毫秒
        m_inputStack->setCurrentWidget(m_timeEdit);
        QTime t(0, 0, 0, 0);
        t = t.addMSecs(static_cast<int>(ms));
        m_timeEdit->setTime(t);
        m_internalMs = ms;
    }
    m_syncing = false;
}
qint64 Time_Dialog::getMilliseconds() const
{
    return m_internalMs;
}
void Time_Dialog::showDialog(QWidget *parent, raw_stringlist m_raw_stringlist, raw_stringlist,
                             region region1,
                             std::function<void(qint64)> onAccepted, std::function<void()> onRejected, raw_stringlist args1)
{
    Time_Dialog *dialog = new Time_Dialog(parent, m_raw_stringlist, args1);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);

    qint64 max_ms = qBound(static_cast<qint64>(0), region1.max_ms, kMaxMs);
    qint64 min_ms = qBound(static_cast<qint64>(0), region1.min_ms, max_ms);
    qint64 value_ms = qBound(min_ms, region1.value_ms, max_ms);

    dialog->m_maxMs = max_ms;
    dialog->m_secondsSpin->setRange(min_ms / 1000.0, max_ms / 1000.0);
    {
        QTime max_qtime(0, 0, 0, 0);
        max_qtime = max_qtime.addMSecs(static_cast<int>(max_ms));
        dialog->m_timeEdit->setMaximumTime(max_qtime);
    }
    dialog->m_internalMs = value_ms;

    int idx = 1;
    if (max_ms < 60000)
    {
        idx = 0;
    }
    {
        QSignalBlocker blocker(dialog->m_modeCombo);
        dialog->m_modeCombo->setCurrentIndex(idx);
    }
    dialog->onModeChanged(idx);
    dialog->translateUI();

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        qint64 ms = dialog->getMilliseconds();
        if (onAccepted)
        {
            onAccepted(ms);
        }
    });

    QObject::connect(dialog, &QDialog::rejected, [onRejected]()
    {
        if (onRejected)
        {
            onRejected();
        }
    });

    dialog->show();
}
Time_Dialog::region::region(qint64 m_min_ms, qint64 m_value_ms, qint64 m_max_ms)
    :min_ms(m_min_ms)
    ,value_ms(m_value_ms)
    ,max_ms(m_max_ms)
{}
Time_Dialog::raw_stringlist::raw_stringlist(QString m_title, QString m_text, QString m_x_str, QString m_object_name)
    :title(m_title)
    ,text(m_text)
    ,x_str(m_x_str)
    ,object_name(m_object_name)
{}
