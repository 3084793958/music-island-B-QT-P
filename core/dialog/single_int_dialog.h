#ifndef SINGLE_INT_DIALOG_H
#define SINGLE_INT_DIALOG_H

#include <QDialog>
#include <QSpinBox>
#include <QLabel>

class Single_Int_Dialog : public QDialog
{
    Q_OBJECT
public:
    struct region
    {
        region(int m_min = INT_MIN, int m_value = 0, int m_step = 1, int m_max = INT_MAX);
        int min = INT_MIN;
        int value = 0;
        int step = 1;
        int max = INT_MAX;
    };
    struct raw_stringlist
    {
        raw_stringlist(QString m_title = "", QString m_text = "", QString m_x_str = "", QString m_object_name = "");
        QString title;
        QString text;
        QString x_str;
        QString object_name;
    };
    explicit Single_Int_Dialog(QWidget *parent, raw_stringlist m_save_raw, raw_stringlist args1);
    static void showDialog(QWidget *parent, raw_stringlist m_raw_stringlist, raw_stringlist tr_item,
                           region region1,
                           std::function<void(int)> onAccepted, std::function<void()> onRejected, raw_stringlist args1 = {});
private:
    void initUI();
private slots:
    void translateUI();
private:
    QSpinBox *m_xNumSpin = nullptr;
    QLabel *text_label = nullptr;
    QLabel *m_xLabel = nullptr;

    raw_stringlist save_raw;
    raw_stringlist args1;
};

#endif // SINGLE_INT_DIALOG_H
