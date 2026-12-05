#include "startupsettings.h"

#include <QProcess>

bool StartupSettings::openLogin()
{
    return QProcess::startDetached(QStringLiteral("kcmshell6"), { QStringLiteral("kcm_plasmalogin") });
}
