#ifndef INFORMATIONLYRIC_H
#define INFORMATIONLYRIC_H

#include <QWidget>
#include <QTimer>
#include <QLabel>
#include <QPushButton>

class InformationLyric : public QWidget
{
    Q_OBJECT
public:
    explicit InformationLyric(QWidget *parent = nullptr);
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    QTimer *button_timer = new QTimer(this);
    QPushButton *only_look = new QPushButton(this);
    bool lyric_can_move = true;
    bool down_to_up = true;
private slots:
    void timer_of_button();
private:
    int m_mousePosX = 0;
    int m_mousePosY = 0;
    bool m_leftMouse = false;
};

#endif
