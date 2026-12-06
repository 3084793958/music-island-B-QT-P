#ifndef SETTINGSSERIALIZER_H
#define SETTINGSSERIALIZER_H

#include <QVariant>
#include <QSettings>

class SettingsSerializer
{
public:
    ///
    /// \brief getIniString
    /// 仅支持IniFormat
    /// \param settings
    /// \return
    ///
    static QString getIniString(const QSettings *settings);

private:
    //来自QT的函数
    static void iniEscapedKey(const QString &key, QByteArray &result);
    static void iniEscapedString(const QString &str, QByteArray &result);
    static void iniEscapedStringList(const QStringList &strs, QByteArray &result);
    static QString variantToString(const QVariant &v);
    static QStringList variantListToStringList(const QVariantList &l);
    static bool isAsciiLetterOrNumber(unsigned int ch);
    static bool isHexDigit(unsigned int ch);
    static char toHexUpper(unsigned int value);
};

#endif // SETTINGSSERIALIZER_H
