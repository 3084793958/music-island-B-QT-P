#include "single_int_dialog.h"

#include <QFormLayout>
#include <QCoreApplication>
#include <QPushButton>
#include <QVBoxLayout>
#include <QLabel>
#include <QDialogButtonBox>


Single_Int_Dialog::Single_Int_Dialog(QWidget *parent, raw_stringlist m_save_raw, raw_stringlist m_args1)
    : QDialog(parent)
    ,save_raw(m_save_raw)
    ,args1(m_args1)
{
    initUI();
}
void Single_Int_Dialog::initUI()
{

    QFormLayout *formLayout = new QFormLayout;

    m_xNumSpin = new QSpinBox;
    m_xLabel = new QLabel;
    formLayout->addRow(m_xLabel, m_xNumSpin);

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    QVBoxLayout *mainLayout = new QVBoxLayout;
    text_label = new QLabel;
    mainLayout->addWidget(text_label);
    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(buttonBox);
    setLayout(mainLayout);

    translateUI();
}
void Single_Int_Dialog::translateUI()
{
    QByteArray ctxData = save_raw.object_name.isEmpty() ? QByteArray("Single_Int_Dialog") : save_raw.object_name.toUtf8();

    QString title_str = QCoreApplication::translate(ctxData, save_raw.title.toUtf8());
    if (!args1.title.isEmpty()) title_str = title_str.arg(args1.title);
    setWindowTitle(title_str);

    if (text_label)
    {
        QString text_str = QCoreApplication::translate(ctxData, save_raw.text.toUtf8());
        if (!args1.text.isEmpty()) text_str = text_str.arg(args1.text);
        text_label->setText(text_str);
    }

    if (m_xLabel)
    {
        QString x_str = QCoreApplication::translate(ctxData, save_raw.x_str.toUtf8());
        if (!args1.x_str.isEmpty()) x_str = x_str.arg(args1.x_str);
        m_xLabel->setText(x_str);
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

void Single_Int_Dialog::showDialog(QWidget *parent, raw_stringlist m_raw_stringlist, raw_stringlist,
                                region region1,
                                std::function<void(int)> onAccepted, std::function<void()> onRejected, raw_stringlist args1)
{
    Single_Int_Dialog *dialog = new Single_Int_Dialog(parent, m_raw_stringlist, args1);//多体问题还有用,不会去解决这个问题
    dialog->setAttribute(Qt::WA_DeleteOnClose);

    dialog->setModal(false);

    dialog->m_xNumSpin->setRange(region1.min, region1.max);
    dialog->m_xNumSpin->setSingleStep(region1.step);
    dialog->m_xNumSpin->setValue(region1.value);

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        int num1 = dialog->m_xNumSpin->value();
        if (onAccepted)
        {
            onAccepted(num1);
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
Single_Int_Dialog::region::region(int m_min, int m_value, int m_step, int m_max)
    :min(m_min)
    ,value(m_value)
    ,step(m_step)
    ,max(m_max)
{}
Single_Int_Dialog::raw_stringlist::raw_stringlist(QString m_title, QString m_text, QString m_x_str, QString m_object_name)
    :title(m_title)
    ,text(m_text)
    ,x_str(m_x_str)
    ,object_name(m_object_name)
{}
