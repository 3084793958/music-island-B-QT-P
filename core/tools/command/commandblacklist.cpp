#include "commandblacklist.h"

#include <QApplication>
#include <QMessageBox>
#include <QProcess>
#include <QRegularExpression>

CommandBlacklist &CommandBlacklist::instance()
{
    static CommandBlacklist inst;
    return inst;
}
CommandBlacklist::CommandBlacklist()
{
    // 危险程序名（会匹配命令开头或 ; | & 后的单词）
    m_dangerousPrograms << "rm" << "dd" << "mkfs" << "shutdown" << "reboot"
                        << "poweroff" << "halt" << "chmod" << "chown"
                        << "sudo" << "su" << "pkexec" << "nc" << "netcat"
                        << "ncat" << "telnet" << "curl" << "wget"
                        << "bash" << "sh" << "zsh" << "eval" << "exec";

    // 危险子串
    m_dangerousSubstrings << "rm -rf /" << "rm -rf /*" << "mkfs."
                          << "dd if=" << "of=/dev/" << ":(){ :|:& };:"
                          << "chmod 777" << "chown root" << "> /dev/sd"
                          << "curl | bash" << "wget | sh";

    // 正则规则
    addRegexRule("rm_rf_root",
                 R"((^|[\s;|&])rm\s+(-[a-zA-Z]*r[a-zA-Z]*f|-[a-zA-Z]*f[a-zA-Z]*r)\s+(/|\*))",
                 "递归强制删除根目录");
    addRegexRule("mkfs",
                 R"((^|[\s;|&])mkfs(\.\w+)?\s)",
                 "格式化文件系统");
    addRegexRule("dd_dev",
                 R"((^|[\s;|&])dd\s+.*of=/dev/)",
                 "直接写入块设备");
    addRegexRule("shutdown",
                 R"((^|[\s;|&])(shutdown|reboot|poweroff|halt)\s)",
                 "关机/重启");
    addRegexRule("fork_bomb",
                 R"(:\(\)\s*\{\s*:\s*\|\s*:\s*&\s*\}\s*;\s*:)",
                 "Fork 炸弹");
    addRegexRule("curl_pipe_shell",
                 R"(curl\s+[^|]*\|\s*(bash|sh|zsh))",
                 "远程脚本直接执行");
    addRegexRule("wget_pipe_shell",
                 R"(wget\s+[^|]*\|\s*(bash|sh|zsh))",
                 "远程脚本直接执行");
    addRegexRule("sudo",
                 R"((^|[\s;|&])(sudo|su|pkexec)\s)",
                 "提权命令");

#ifdef USE_PLATFORM_WIN32
    m_dangerousPrograms << "format" << "diskpart" << "bcdedit"
                        << "reg" << "cipher" << "vssadmin";
    m_dangerousSubstrings << "del /f /s /q" << "rd /s /q"
                          << "format c:" << "bcdedit /delete";
    addRegexRule("del_force",   R"((^|[\s&|])del\s+/[a-zA-Z]*[fFsS])", "强制删除");
    addRegexRule("rd_force",    R"((^|[\s&|])rd\s+/[a-zA-Z]*[sS])",  "强制删除目录");
    addRegexRule("format_drive",R"((^|[\s&|])format\s+[a-zA-Z]:)",    "格式化磁盘");
    addRegexRule("bcdedit",     R"((^|[\s&|])bcdedit\s)",             "修改启动配置");
    addRegexRule("diskpart",    R"((^|[\s&|])diskpart\b)",            "磁盘管理");
#endif
}
void CommandBlacklist::addRegexRule(const QString &name,
                                    const QString &pattern,
                                    const QString &description)
{
    m_regexRules.append({name,
                         description,
                         QRegularExpression(pattern, QRegularExpression::CaseInsensitiveOption)});
}
bool CommandBlacklist::match(const QString &command,
                             QStringList &matched,
                             QString &reason) const
{
    const QString normalized = command.trimmed();
    if (normalized.isEmpty())
    {
        return false;
    }

    // 1. 危险程序名：匹配 (^|[\s;|&])程序名(\s|$)
    for (const QString &prog : m_dangerousPrograms)
    {
        const QString pattern = QString(R"((^|[\s;|&])%1(\s|$))")
                                    .arg(QRegularExpression::escape(prog));
        QRegularExpression re(pattern, QRegularExpression::CaseInsensitiveOption);
        if (re.match(normalized).hasMatch())
        {
            matched << QString("危险程序: %1").arg(prog);
        }
    }

    // 2. 危险子串
    for (const QString &sub : m_dangerousSubstrings)
    {
        if (normalized.contains(sub, Qt::CaseInsensitive))
        {
            matched << QString("危险子串: %1").arg(sub);
        }
    }

    // 3. 正则规则
    for (const Rule &rule : m_regexRules)
    {
        if (rule.regex.match(normalized).hasMatch())
        {
            matched << QString("%1: %2").arg(rule.name, rule.description);
        }
    }

    if (!matched.isEmpty())
    {
        reason = matched.join("\n");
        return true;
    }
    return false;
}

bool CommandBlacklist::confirmExecution(const QString &command, QWidget *parent)
{
    QStringList matched;
    QString reason;

    if (!match(command, matched, reason))
    {
        return true; // 未命中，允许执行
    }


    // 非 GUI 环境默认拒绝
    if (!QApplication::instance())
    {
        return false;
    }

    QMessageBox msgBox(parent);
    msgBox.setIcon(QMessageBox::Warning);
    msgBox.setWindowTitle(QObject::tr("安全警告"));
    msgBox.setText(QObject::tr("即将执行的命令命中黑名单，可能存在安全风险。"));
    msgBox.setInformativeText(
        QObject::tr("命令：\n%1\n\n匹配规则：\n%2\n\n是否仍要执行？")
            .arg(command, reason));
    msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    msgBox.setDefaultButton(QMessageBox::No); // 默认取消
    msgBox.setButtonText(QMessageBox::Yes, QObject::tr("仍要执行"));
    msgBox.setButtonText(QMessageBox::No, QObject::tr("取消"));

    return msgBox.exec() == QMessageBox::Yes;
}
