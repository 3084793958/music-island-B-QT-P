#include "trans_action.h"

QList<TranslatableBase *> TranslatableBase::s_instances;

TranslatableBase::TranslatableBase(const QString &text, const QString &context)
    : m_originalText(text), m_context(context)
{
    s_instances.append(this);
}
TranslatableBase::~TranslatableBase()
{
    s_instances.removeAll(this);
}
void TranslatableBase::retranslateAll()
{
    for (TranslatableBase *obj : s_instances)
    {
        obj->retranslate();
    }
}

// Trans_Action
Trans_Action::Trans_Action(const QString &t, const QString &text, const QString &context, QObject *parent)
    : QAction(t, parent), TranslatableBase(text, context)
{
    retranslate();
}
void Trans_Action::retranslate()
{
    QByteArray ctxData = m_context.isEmpty() ? QByteArray("Trans_Action") : m_context.toUtf8();
    QByteArray textData = m_originalText.toUtf8();
    setText(QCoreApplication::translate(ctxData, textData));
}

// Trans_Menu
Trans_Menu::Trans_Menu(const QString &t, const QString &title, const QString &context, QWidget *parent)
    : QMenu(t, parent), TranslatableBase(title, context)
{
    retranslate();
}
void Trans_Menu::retranslate()
{
    QByteArray ctxData = m_context.isEmpty() ? QByteArray("Trans_Menu") : m_context.toUtf8();
    QByteArray textData = m_originalText.toUtf8();
    setTitle(QCoreApplication::translate(ctxData, textData));
}

// Trans_PushButton
Trans_PushButton::Trans_PushButton(const QString &t, const QString &text, const QString &context, QWidget *parent)
    : QPushButton(t, parent), TranslatableBase(text, context)
{
    retranslate();
}
void Trans_PushButton::retranslate()
{
    QByteArray ctxData = m_context.isEmpty() ? QByteArray("Trans_PushButton") : m_context.toUtf8();
    QByteArray textData = m_originalText.toUtf8();
    setText(QCoreApplication::translate(ctxData, textData));
}

// Trans_CheckBox
Trans_CheckBox::Trans_CheckBox(const QString &t, const QString &text, const QString &context, QWidget *parent)
    : QCheckBox(t, parent), TranslatableBase(text, context)
{
    retranslate();
}
void Trans_CheckBox::retranslate()
{
    QByteArray ctxData = m_context.isEmpty() ? QByteArray("Trans_CheckBox") : m_context.toUtf8();
    QByteArray textData = m_originalText.toUtf8();
    setText(QCoreApplication::translate(ctxData, textData));
}

// Trans_Label
Trans_Label::Trans_Label(const QString &t, const QString &text, const QString &context, QWidget *parent)
    : QLabel(t, parent), TranslatableBase(text, context)
{
    retranslate();
}
void Trans_Label::retranslate()
{
    QByteArray ctxData = m_context.isEmpty() ? QByteArray("Trans_Label") : m_context.toUtf8();
    QByteArray textData = m_originalText.toUtf8();
    setText(QCoreApplication::translate(ctxData, textData));
}
