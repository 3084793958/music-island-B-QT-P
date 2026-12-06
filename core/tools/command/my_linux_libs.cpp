#include "my_linux_libs.h"

#include <QProcess>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QDir>
#include <QSettings>
#include <QRegularExpression>
#include <math.h>

#include <iostream>
#include <string>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <cstring>
#include <cerrno>
#include <cstdint>

#include "commandblacklist.h"


#ifndef USE_PLATFORM_WIN32

void My_Linux_Libs::make_command(const QString &running_path, const QString &process_string)
{
    if (process_string.isEmpty())
    {
        return;
    }
    if (!CommandBlacklist::instance().confirmExecution(process_string, nullptr))
    {
        return;
    }
    QProcess process;
    process.setProgram("/bin/bash");
    if (pathExists(running_path) && isDirectory(running_path))
    {
        process.setWorkingDirectory(running_path);
    }
    process.setArguments(QStringList() << "-c" << process_string);
    process.setStandardOutputFile(null_device());
    process.setStandardErrorFile(null_device());
    process.startDetached();
}
QString My_Linux_Libs::null_device()
{
    return "/dev/null";
}
bool My_Linux_Libs::atomicReplace(const QString &tempPath, const QString &targetPath)
{
    QByteArray tempUtf8 = tempPath.toUtf8();
    QByteArray targetUtf8 = targetPath.toUtf8();
    if (::rename(tempUtf8.constData(), targetUtf8.constData()) == 0)
    {
        return true;
    }
    return false;
}
bool My_Linux_Libs::setPermissions600(const QString &filePath)
{
    QByteArray pathUtf8 = filePath.toUtf8();
    if (::chmod(pathUtf8.constData(), S_IRUSR | S_IWUSR) == 0)
    {
        return true;
    }
    return false;
}
void My_Linux_Libs::expandPath(QString &expandedPath)
{
    if (expandedPath.startsWith('~'))
    {
        if (expandedPath.size() == 1 || expandedPath.at(1) == '/')
        {
            expandedPath.replace(0, 1, QDir::homePath());
        }
    }
}
bool My_Linux_Libs::pathExists(const QString &path)
{
    QFileInfo info(path);
    return info.exists();
}
bool My_Linux_Libs::isDirectory(const QString &path)
{
    QFileInfo info(path);
    return info.isDir();
}
bool My_Linux_Libs::isFile(const QString &path)
{
    QFileInfo info(path);
    return info.isFile();
}

#else  // USE_PLATFORM_WIN32

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef _WIN32_WINNT
#  define _WIN32_WINNT 0x0600
#endif

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QProcess>
#include <cmath>

#define NTDDI_VERSION 0x06010000  // 或 NTDDI_WIN7

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <psapi.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <iphlpapi.h>
#include <netioapi.h>

void My_Linux_Libs::make_command(const QString &running_path, const QString &process_string)
{
    if (process_string.isEmpty())
    {
        return;
    }
    if (!CommandBlacklist::instance().confirmExecution(process_string, nullptr))
    {
        return;
    }
    QProcess process;
    process.setProgram("cmd.exe");
    if (pathExists(running_path) && isDirectory(running_path))
    {
        process.setWorkingDirectory(running_path);
    }
    process.setArguments(QStringList() << "/c" << process_string);
    process.setStandardOutputFile(null_device());
    process.setStandardErrorFile(null_device());
    process.startDetached();
}
QString My_Linux_Libs::null_device()
{
    return QStringLiteral("NUL");
}
bool My_Linux_Libs::atomicReplace(const QString &tempPath, const QString &targetPath)
{
    return MoveFileExW(reinterpret_cast<const wchar_t *>(tempPath.utf16()),
                       reinterpret_cast<const wchar_t *>(targetPath.utf16()),
                       MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
}
bool My_Linux_Libs::setPermissions600(const QString &)
{
    return true;
}
void My_Linux_Libs::expandPath(QString &p)
{
    if (p.startsWith('~') && (p.size() == 1 || p.at(1) == '/'))
    {
        p.replace(0, 1, QDir::homePath());
    }
}
bool My_Linux_Libs::pathExists(const QString &p)
{
    return QFileInfo(p).exists();
}
bool My_Linux_Libs::isDirectory(const QString &p)
{
    return QFileInfo(p).isDir();
}
bool My_Linux_Libs::isFile(const QString &p)
{
    return QFileInfo(p).isFile();
}

#endif // USE_PLATFORM_WIN32
