#include "no_style_combobox.h"

#include <QMenu>
#include <QLineEdit>
#include <QPainter>

No_Style_ComboBox::No_Style_ComboBox(QWidget *parent)
    : QComboBox(parent)
{
    if (isEditable())
    {
        lineEdit()->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(lineEdit(), &QLineEdit::customContextMenuRequested, this, [=](const QPoint &pos)
        {
            QMenu *defaultMenu = lineEdit()->createStandardContextMenu();

            QMenu *menu = new QMenu(nullptr);
            menu->addActions(defaultMenu->actions());

            defaultMenu->deleteLater();

            menu->exec(lineEdit()->mapToGlobal(pos));

            delete menu;
        });
    }

    setFocusPolicy(Qt::StrongFocus);
}
void No_Style_ComboBox::mousePressEvent(QMouseEvent *)
{
    m_pressed = true;
    update();
    showPopup();
}
void No_Style_ComboBox::showPopup()
{
    if (count() <= 0)
    {
        m_pressed = false;
        update();
        return;
    }

    //偷菜单
    QMenu *popupMenu = new QMenu(nullptr);

    //同步QComboBox选项到QMenu菜单项
    const int currentSelectedIndex = currentIndex();
    for (int i = 0; i < count(); ++i)
    {
        const QString itemTextStr = itemText(i);
        QAction *action = popupMenu->addAction(itemTextStr);
        action->setData(i);
        if (i == currentSelectedIndex)
        {
            action->setCheckable(true);
            action->setChecked(true);
        }
    }

    const QPoint popupGlobalPos = mapToGlobal(QPoint(0, height()));

    QAction *selectedAction = popupMenu->exec(popupGlobalPos);
    if (selectedAction)
    {
        const int newIndex = selectedAction->data().toInt();
        setCurrentIndex(newIndex);
        emit activated(newIndex);
    }

    delete popupMenu;

    hidePopup();
    m_pressed = false;
    update();
}
void No_Style_ComboBox::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    QStyleOptionComboBox opt;
    initStyleOption(&opt);

    opt.subControls = QStyle::SC_ComboBoxFrame | QStyle::SC_ComboBoxArrow;
    style()->drawComplexControl(QStyle::CC_ComboBox, &opt, &painter, this);


    QRect arrowRect = style()->subControlRect(QStyle::CC_ComboBox, &opt, QStyle::SC_ComboBoxArrow, this);

    if (!isEditable())
    {
        QRect textRect = rect().adjusted(4, 2, -arrowRect.height(), -2);
        QString text = currentText();
        QPalette pal = palette();
        pal.setColor(QPalette::Text, m_pressed ? palette().color(QPalette::Highlight) : pal.color(QPalette::Text));
        style()->drawItemText(&painter, textRect, Qt::AlignCenter | Qt::AlignVCenter, pal, isEnabled(), text, QPalette::Text);
    }
}
