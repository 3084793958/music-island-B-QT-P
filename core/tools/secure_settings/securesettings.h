#ifndef SECURESETTINGS_H
#define SECURESETTINGS_H

#include <QSettings>

class SecureSettings : public QSettings
{
public:
    SecureSettings(const QString &secureFilePath);

    ~SecureSettings();

    void syncSecure(bool from_button);

private:
    QString m_secureFilePath;
};

#endif // SECURESETTINGS_H
