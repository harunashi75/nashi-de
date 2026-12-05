#include "welcomesettings.h"

#include "welcomestate.h"

#include <QCoreApplication>
#include <QProcess>
#include <QSettings>

WelcomeSettings::WelcomeSettings(QObject *parent)
    : QObject(parent)
{
}

void WelcomeSettings::finish()
{
    // Préférences du bureau, celles que lit le shell
    QSettings preferences(QStringLiteral("Nashi"), QStringLiteral("NashiDesktop"));
    WelcomeState::markDone(preferences);
}

void WelcomeSettings::openWelcome()
{
    QProcess::startDetached(QCoreApplication::applicationFilePath(), { QStringLiteral("--welcome") });
}

void WelcomeSettings::openSettings()
{
    QProcess::startDetached(QCoreApplication::applicationFilePath(), {});
}
