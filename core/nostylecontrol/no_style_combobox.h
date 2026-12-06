#ifndef NO_STYLE_COMBOBOX_H
#define NO_STYLE_COMBOBOX_H

#include <QComboBox>

class No_Style_ComboBox : public QComboBox
{
    Q_OBJECT
public:
    explicit No_Style_ComboBox(QWidget *parent = nullptr);
    void showPopup() override;
protected:
    void mousePressEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    bool m_pressed = false;
};

#endif // NO_STYLE_COMBOBOX_H
