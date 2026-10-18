#include "informationlyric.h"

#include <QMouseEvent>
#include <QCursor>
#include <QGuiApplication>
#include <QScreen>

InformationLyric::InformationLyric(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_X11NetWmWindowTypeDock, true);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAutoFillBackground(false);
    button_timer->setInterval(30);
    connect(button_timer, &QTimer::timeout, this, &InformationLyric::timer_of_button);
    button_timer->start();
    only_look->setText(nullptr);
    only_look->move(0, 0);
    only_look->resize(700, 90);
    only_look->setStyleSheet(QString("background:rgba(%1,%2,%3,%4)").arg(255).arg(255).arg(255).arg(10));
    only_look->lower();
    only_look->setEnabled(false);
}
void InformationLyric::mousePressEvent(QMouseEvent *event)
{
    if (lyric_can_move)
    {
        if (event->button() == Qt::LeftButton)
        {
            m_leftMouse = true;
        }
        else
        {
            m_leftMouse = false;
        }
        m_mousePosX = event->globalPos().x() - pos().x();
        m_mousePosY = event->globalPos().y() - pos().y();
        event->accept();
    }
}
void InformationLyric::mouseReleaseEvent(QMouseEvent *event)
{
    Q_UNUSED(event);
    m_leftMouse = false;
    setCursor(QCursor(Qt::ArrowCursor));
}
void InformationLyric::mouseMoveEvent(QMouseEvent *event)
{
    if (lyric_can_move && m_leftMouse && (event->buttons() & Qt::LeftButton))
    {
        setCursor(QCursor(Qt::OpenHandCursor));
        move(event->globalPos().x() - m_mousePosX, event->globalPos().y() - m_mousePosY);
        event->accept();
    }
}
void InformationLyric::timer_of_button()
{
    if (!lyric_can_move && width() != 0)
    {
        QPoint g = QCursor::pos();
        int dx = g.x() - pos().x();
        int dy = g.y() - pos().y();
        if (dx >= 0 && dx <= 700 && dy >= 0 && dy <= 90)
        {
            QRect screenRect = QGuiApplication::primaryScreen()->geometry();
            if (down_to_up)
            {
                down_to_up = false;
                move(screenRect.width() / 2 - 350, screenRect.height() - 175);
            }
            else
            {
                down_to_up = true;
                move(screenRect.width() / 2 - 350, 175);
            }
        }
    }
}
