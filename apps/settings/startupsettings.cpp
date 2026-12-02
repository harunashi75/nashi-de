#include "startupsettings.h"

#include <QClipboard>
#include <QFileInfo>
#include <QGuiApplication>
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

bool StartupSettings::copyLoginBackgroundPath()
{
    const auto path = QStringLiteral(NASHI_LOGIN_BACKGROUND);
    if (!QFileInfo(path).isFile())
        return false;

    QGuiApplication::clipboard()->setText(path);
    return true;
}
