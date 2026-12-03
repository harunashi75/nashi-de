#include "startupsettings.h"

#include <QProcess>

bool StartupSettings::openAutostart()
{
    return QProcess::startDetached(QStringLiteral("kcmshell6"), { QStringLiteral("kcm_autostart") });
}

bool StartupSettings::openLogin()
{
    return QProcess::startDetached(QStringLiteral("kcmshell6"), { QStringLiteral("kcm_plasmalogin") });
}

bool StartupSettings::openUsers()
{
    return QProcess::startDetached(QStringLiteral("kcmshell6"), { QStringLiteral("kcm_users") });
}
