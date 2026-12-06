#ifndef SECUREFILESAVER_H
#define SECUREFILESAVER_H

class QString;

class SecureFileSaver
{
public:
    static bool save(const QString &content, const QString &targetPath, bool from_button);
};

#endif // SECUREFILESAVER_H
