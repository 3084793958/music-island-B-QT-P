#include "securesettings.h"
#include "settingsserializer.h"
#include "securefilesaver.h"
#include "core/tools/command/my_linux_libs.h"

SecureSettings::SecureSettings(const QString &secureFilePath)
    : QSettings(My_Linux_Libs::null_device(), IniFormat),
      m_secureFilePath(secureFilePath)
{}
SecureSettings::~SecureSettings()
{
    clear();
}
void SecureSettings::syncSecure(bool from_button)
{
    if (!m_secureFilePath.isEmpty())
    {
        QString content = SettingsSerializer::getIniString(this);
        SecureFileSaver::save(content, m_secureFilePath, from_button);
    }
}
