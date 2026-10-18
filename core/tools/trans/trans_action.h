#ifndef TRANS_ACTION_H
#define TRANS_ACTION_H

#include <QAction>
#include <QMenu>
#include <QPushButton>
#include <QCheckBox>
#include <QLabel>
#include <QCoreApplication>
#include <QList>

class TranslatableBase
{
public:
    TranslatableBase(const QString &text, const QString &context = QString());
    virtual ~TranslatableBase();
    virtual void retranslate() = 0;
    static void retranslateAll();
protected:
    QString m_originalText;
    QString m_context;
private:
    static QList<TranslatableBase *> s_instances;
};

class Trans_Action : public QAction, public TranslatableBase
{
public:
    Trans_Action(const QString &t, const QString &text, const QString &context = QString(), QObject *parent = nullptr);
    virtual void retranslate() override;
};
class Trans_Menu : public QMenu, public TranslatableBase
{
public:
    Trans_Menu(const QString &t, const QString &title, const QString &context = QString(), QWidget *parent = nullptr);
    virtual void retranslate() override;
};
class Trans_PushButton : public QPushButton, public TranslatableBase
{
public:
    Trans_PushButton(const QString &t, const QString &text, const QString &context = QString(), QWidget *parent = nullptr);
    virtual void retranslate() override;
};
class Trans_CheckBox : public QCheckBox, public TranslatableBase
{
public:
    Trans_CheckBox(const QString &t, const QString &text, const QString &context = QString(), QWidget *parent = nullptr);
    virtual void retranslate() override;
};
class Trans_Label : public QLabel, public TranslatableBase
{
public:
    Trans_Label(const QString &t, const QString &text, const QString &context = QString(), QWidget *parent = nullptr);
    virtual void retranslate() override;
};

#endif // TRANS_ACTION_H
