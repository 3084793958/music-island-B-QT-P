#ifndef MEDIA_WIDGETACTION_BUTTON_H
#define MEDIA_WIDGETACTION_BUTTON_H

#include <QPushButton>
#include <QColor>
#include <QFont>
#include <QPaintEvent>
#include <QEvent>

class Media_WidgetAction_Button : public QPushButton
{
    Q_OBJECT
public:
    explicit Media_WidgetAction_Button(QWidget *parent = nullptr);
    void setTextColor(const QColor &color);
    void setTextFont(const QFont &font);
protected:
    void paintEvent(QPaintEvent *event) override;
    bool event(QEvent *e) override;
private:
    QColor m_text_color;
    QFont m_font;
};

#endif // MEDIA_WIDGETACTION_BUTTON_H
