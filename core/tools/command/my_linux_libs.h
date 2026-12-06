#ifndef MY_LINUX_LIBS_H
#define MY_LINUX_LIBS_H

#include <cstddef>

class QString;

#include <QVector>

struct My_Linux_Libs
{
public:
    static void make_command(const QString &running_path, const QString &process_string);
    static QString null_device();
    static bool atomicReplace(const QString &tempPath, const QString &targetPath);
    static bool setPermissions600(const QString &filePath);
    static void expandPath(QString &expandedPath);

private:
    static bool pathExists(const QString &path);
    static bool isDirectory(const QString &path);
    static bool isFile(const QString &path);
};

#endif // MY_LINUX_LIBS_H
