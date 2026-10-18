#ifndef TIME_DIALOG_H
#define TIME_DIALOG_H

#include <QDialog>
#include <QTimeEdit>
#include <QDoubleSpinBox>
#include "core/nostylecontrol/no_style_combobox.h"
#include <QStackedWidget>
#include <QLabel>
#include <functional>

class Time_Dialog : public QDialog
{
    Q_OBJECT
public:
    struct region
    {
        region(qint64 m_min_ms = 0, qint64 m_value_ms = 0, qint64 m_max_ms = 3599999);
        qint64 min_ms = 0;
        qint64 value_ms = 0;
        qint64 max_ms = 3599999;
    };
    struct raw_stringlist
    {
        raw_stringlist(QString m_title = "", QString m_text = "", QString m_x_str = "", QString m_object_name = "");
        QString title;
        QString text;
        QString x_str;
        QString object_name;
    };
    explicit Time_Dialog(QWidget *parent, raw_stringlist m_save_raw, raw_stringlist args1);
    static void showDialog(QWidget *parent, raw_stringlist m_raw_stringlist, raw_stringlist tr_item,
                           region region1,
                           std::function<void(qint64)> onAccepted, std::function<void()> onRejected, raw_stringlist args1 = {});
    qint64 getMilliseconds() const;
private:
    void initUI();
    static QString formatMs(qint64 ms);
private slots:
    void translateUI();
    void onModeChanged(int index);
private:
    No_Style_ComboBox *m_modeCombo = nullptr;
    QLabel *m_modeLabel = nullptr;
    QStackedWidget *m_inputStack = nullptr;
    QTimeEdit *m_timeEdit = nullptr;
    QDoubleSpinBox *m_secondsSpin = nullptr;
    QLabel *text_label = nullptr;
    QLabel *m_xLabel = nullptr;
    QLabel *m_maxLabel = nullptr;

    qint64 m_internalMs = 0;
    qint64 m_maxMs = 3599999;
    bool m_syncing = false;

    raw_stringlist save_raw;
    raw_stringlist args1;
};

#endif // TIME_DIALOG_H
