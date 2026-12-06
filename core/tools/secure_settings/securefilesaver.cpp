#include "securefilesaver.h"

#include <QTemporaryFile>
#include <QFileInfo>
#include <QDir>
#include <QMessageBox>

#include "core/tools/command/my_linux_libs.h"

bool SecureFileSaver::save(const QString &content, const QString &targetPath, bool from_button)
{
    if (targetPath.isEmpty())
    {
        return false;
    }

    QString exp_targetPath = targetPath;

    My_Linux_Libs::expandPath(exp_targetPath);

    QFileInfo info(exp_targetPath);
    QString finalTargetPath;
    if (info.isDir())
    {
        finalTargetPath = info.absoluteFilePath() + "/Music_Island_Config.ini";
    }
    else
    {
        finalTargetPath = info.absoluteFilePath();
    }

    QFileInfo finalInfo(finalTargetPath);
    QString dirPath = finalInfo.absolutePath();
    if (!QDir().mkpath(dirPath))
    {
        return false;
    }


    QTemporaryFile tempFile;
    tempFile.setFileTemplate(finalTargetPath + ".XXXXXX.tmp");
    tempFile.setAutoRemove(false);

    if (!tempFile.open())
    {
        return false;
    }

    QString tempPath = tempFile.fileName();


    if (!My_Linux_Libs::setPermissions600(tempPath))
    {
        if (!from_button)
        {
            tempFile.remove();
            return false;
        }
        QMessageBox::StandardButton name_ans = QMessageBox::question(nullptr, QObject::tr("确认信息"), QObject::tr("保存文件时遇到权限不合格,是否强制保存"));
        if (name_ans != QMessageBox::Yes)
        {
            tempFile.remove();
            return false;
        }
    }


    QByteArray utf8Data = content.toUtf8();
    qint64 written = tempFile.write(utf8Data);
    if (written != utf8Data.size())
    {
        tempFile.remove();
        return false;
    }
    tempFile.close();


    if (!My_Linux_Libs::atomicReplace(tempPath, finalTargetPath))
    {
        QFile::remove(tempPath);
        return false;
    }

    My_Linux_Libs::setPermissions600(finalTargetPath);

    return true;
}
