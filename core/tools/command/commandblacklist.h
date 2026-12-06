#ifndef COMMANDBLACKLIST_H
#define COMMANDBLACKLIST_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QRegularExpression>
#include <QList>
#include <QWidget>

class CommandBlacklist
{
public:
    static CommandBlacklist &instance();

    // 返回 true 表示允许执行；false 表示用户取消或非 GUI 环境拒绝
    bool confirmExecution(const QString &command, QWidget *parent = nullptr);

private:
    CommandBlacklist();
    Q_DISABLE_COPY(CommandBlacklist)

    struct Rule
    {
        QString name;
        QString description;
        QRegularExpression regex;
    };

    QList<Rule> m_regexRules;
    QStringList m_dangerousPrograms;
    QStringList m_dangerousSubstrings;

    bool match(const QString &command, QStringList &matched, QString &reason) const;
    void addRegexRule(const QString &name, const QString &pattern, const QString &description);
};

#endif // COMMANDBLACKLIST_H
