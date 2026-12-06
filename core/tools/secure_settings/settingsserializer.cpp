#include "settingsserializer.h"

#include <QMap>
#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QChar>
#include <QRect>
#include <QSize>
#include <QPoint>
#include <QDataStream>

QString SettingsSerializer::getIniString(const QSettings *settings)
{
    if (!settings || settings->format() != QSettings::IniFormat)
    {
        return QString();
    }

    QStringList allKeys = settings->allKeys();
    QMap<QString, QMap<QString, QVariant> > sections;
    for (const QString &fullKey : allKeys)
    {
        int slash = fullKey.indexOf('/');
        QString section, key;
        if (slash == -1)
        {
            section = "General";//无节时归入[General]
            key = fullKey;
        }
        else
        {
            section = fullKey.left(slash);
            key = fullKey.mid(slash + 1);
        }
        sections[section][key] = settings->value(fullKey);
    }

    QString result;
    for (auto secIt = sections.begin(); secIt != sections.end(); ++secIt)
    {
        if (secIt != sections.begin())
        {
            result += '\n';
        }

        QByteArray escapedSection;
        iniEscapedKey(secIt.key(), escapedSection);
        if (escapedSection.isEmpty())
        {
            result += "[General]";
        }
        else if (escapedSection.compare("general", Qt::CaseInsensitive) == 0)
        {
            result += "[%General]";
        }
        else
        {
            result += '[' + QString::fromLatin1(escapedSection) + ']';
        }
        result += '\n';

        const QMap<QString, QVariant> &entries = secIt.value();
        for (auto entryIt = entries.begin(); entryIt != entries.end(); ++entryIt)
        {
            QByteArray block;
            iniEscapedKey(entryIt.key(), block);
            block += '=';

            const QVariant &value = entryIt.value();
            if (value.type() == QVariant::StringList || (value.type() == QVariant::List && value.toList().size() != 1))
            {
                QStringList strList = variantListToStringList(value.toList());
                iniEscapedStringList(strList, block);
            }
            else
            {
                QString strValue = variantToString(value);
                iniEscapedString(strValue, block);
            }
            block += '\n';
            result += QString::fromUtf8(block);
        }
    }
    return result;
}

void SettingsSerializer::iniEscapedKey(const QString &key, QByteArray &result)
{
    result.reserve(result.size() + key.size() * 3 / 2);
    for (QChar ch : key)
    {
        uint uc = ch.unicode();
        if (uc == '/')
        {
            result += '\\';
        }
        else if (isAsciiLetterOrNumber(uc) || uc == '_' || uc == '-' || uc == '.')
        {
            result += char(uc);
        }
        else if (uc <= 0xFF)
        {
            result += '%';
            result += toHexUpper(uc / 16);
            result += toHexUpper(uc % 16);
        }
        else
        {
            result += "%U";
            QByteArray hexCode;
            for (int j = 0; j < 4; ++j)
            {
                hexCode.prepend(toHexUpper(uc % 16));
                uc >>= 4;
            }
            result += hexCode;
        }
    }
}
void SettingsSerializer::iniEscapedString(const QString &str, QByteArray &result)
{
    bool needsQuotes = false;
    bool escapeNextIfDigit = false;
    const bool useCodec = !(str.startsWith("@ByteArray(") || str.startsWith("@Variant(") || str.startsWith("@DateTime("));
    const int startPos = result.size();
    result.reserve(startPos + str.size() * 3 / 2);

    for (QChar qch : str)
    {
        uint ch = qch.unicode();

        if (ch == ';' || ch == ',' || ch == '=')
            needsQuotes = true;

        if (escapeNextIfDigit && isHexDigit(ch))
        {
            result += "\\x" + QByteArray::number(static_cast<int>(ch), 16);
            continue;
        }
        escapeNextIfDigit = false;

        switch (ch)
        {
        case '\0':
        {
            result += "\\0";
            escapeNextIfDigit = true;
            break;
        }
        case '\a':
        {
            result += "\\a";
            break;
        }
        case '\b':
        {
            result += "\\b";
            break;
        }
        case '\f':
        {
            result += "\\f";
            break;
        }
        case '\n':
        {
            result += "\\n";
            break;
        }
        case '\r':
        {
            result += "\\r";
            break;
        }
        case '\t':
        {
            result += "\\t";
            break;
        }
        case '\v':
        {
            result += "\\v";
            break;
        }
        case '"':
        case '\\':
        {
            result += '\\';
            result += char(ch);
            break;
        }
        default:
        {
            if (ch <= 0x1F || (ch >= 0x7F && !useCodec))
            {
                result += "\\x" + QByteArray::number(static_cast<int>(ch), 16);
                escapeNextIfDigit = true;
            }
            else if (useCodec)
            {
                result += QString(qch).toUtf8();
            }
            else
            {
                result += char(ch);
            }
            break;
        }
        }
    }

    if (needsQuotes || (startPos < result.size() && (result.at(startPos) == ' ' || result.at(result.size() - 1) == ' ')))
    {
        result.insert(startPos, '"');
        result += '"';
    }
}
void SettingsSerializer::iniEscapedStringList(const QStringList &strs, QByteArray &result)
{
    if (strs.isEmpty())
    {
        result += "@Invalid()";
    }
    else
    {
        for (int i = 0; i < strs.size(); ++i)
        {
            if (i != 0)
            {
                result += ", ";
            }
            iniEscapedString(strs.at(i), result);
        }
    }
}
QString SettingsSerializer::variantToString(const QVariant &v)
{
    QString result;
    switch (v.type())
    {
    case QVariant::Invalid:
    {
        result = "@Invalid()";
        break;
    }
    case QVariant::ByteArray:
    {
        QByteArray a = v.toByteArray();
        result = "@ByteArray(" + QString::fromLatin1(a) + ')';
        break;
    }
    case QVariant::String:
    case QVariant::LongLong:
    case QVariant::ULongLong:
    case QVariant::Int:
    case QVariant::UInt:
    case QVariant::Bool:
    case QVariant::Double:
    {
        result = v.toString();
        if (result.contains(QChar::Null))
        {
            result = "@String(" + result + ')';
        }
        else if (result.startsWith('@'))
        {
            result.prepend('@');
        }
        break;
    }
    case QVariant::Rect:
    {
        QRect r = v.toRect();
        result = QString("@Rect(%1 %2 %3 %4)").arg(r.x()).arg(r.y()).arg(r.width()).arg(r.height());
        break;
    }
    case QVariant::Size:
    {
        QSize s = v.toSize();
        result = QString("@Size(%1 %2)").arg(s.width()).arg(s.height());
        break;
    }
    case QVariant::Point:
    {
        QPoint p = v.toPoint();
        result = QString("@Point(%1 %2)").arg(p.x()).arg(p.y());
        break;
    }

    default:
    {
    #ifndef QT_NO_DATASTREAM
        QDataStream::Version version;
        const char *typeSpec;
        if (v.userType() == QMetaType::QDateTime)
        {
            version = QDataStream::Qt_5_6;
            typeSpec = "@DateTime(";
        }
        else
        {
            version = QDataStream::Qt_4_0;
            typeSpec = "@Variant(";
        }
        QByteArray a;
        {
            QDataStream s(&a, QIODevice::WriteOnly);
            s.setVersion(version);
            s << v;
        }
        result = QString::fromLatin1(typeSpec) + QString::fromLatin1(a.constData(), a.size()) + QLatin1Char(')');
    #else
        result = v.toString();
    #endif
        break;
    }
    }
    return result;
}

QStringList SettingsSerializer::variantListToStringList(const QVariantList &l)
{
    QStringList result;
    result.reserve(l.size());
    for (const QVariant &v : l)
    {
        result.append(variantToString(v));
    }
    return result;
}
bool SettingsSerializer::isAsciiLetterOrNumber(uint ch)
{
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9');
}
bool SettingsSerializer::isHexDigit(uint ch)
{
    return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F');
}
char SettingsSerializer::toHexUpper(uint value)
{
    static const char hex[] = "0123456789ABCDEF";
    return hex[value & 0xF];
}
