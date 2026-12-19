#include "powerpolicy.h"

#include <KConfig>
#include <KConfigGroup>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

namespace
{
QString readFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(file.readAll()).trimmed();
}

struct Defaults
{
    int displayOff;
    int action;
    int actionDelay;
};

// Valeurs de Nashi quand powerdevilrc ne dit rien : sur secteur, l'écran
// s'éteint mais l'ordinateur reste allumé (téléchargements, musique) ;
// sur batterie, il se met en veille.
Defaults defaults(const QString &source)
{
    if (source == QLatin1String("LowBattery"))
        return {60, PowerPolicy::Sleep, 300};
    if (source == QLatin1String("Battery"))
        return {300, PowerPolicy::Sleep, 900};
    return {600, PowerPolicy::None, 1800};
}
}

namespace PowerPolicy
{
QString source(const QString &powerSupplyDir, int lowBatteryPercent)
{
    const QDir dir(powerSupplyDir);
    bool battery = false, mains = false, mainsOnline = false, discharging = false;
    int percent = -1;

    for (const QString &device : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString base = dir.filePath(device);
        const QString type = readFile(base + QStringLiteral("/type"));
        if (type.compare(QLatin1String("Mains"), Qt::CaseInsensitive) == 0) {
            mains = true;
            mainsOnline |= readFile(base + QStringLiteral("/online")) == QLatin1String("1");
        } else if (type.compare(QLatin1String("Battery"), Qt::CaseInsensitive) == 0) {
            // Une souris ou un casque sans fil a aussi une batterie
            if (readFile(base + QStringLiteral("/scope")).compare(QLatin1String("Device"), Qt::CaseInsensitive) == 0)
                continue;
            battery = true;
            bool ok = false;
            const int capacity = readFile(base + QStringLiteral("/capacity")).toInt(&ok);
            if (ok && (percent < 0 || capacity < percent))
                percent = capacity;
            discharging |= readFile(base + QStringLiteral("/status")).compare(
                QLatin1String("Discharging"), Qt::CaseInsensitive) == 0;
        }
    }

    if (!battery)
        return QStringLiteral("AC");
    const bool onBattery = mains ? !mainsOnline : discharging;
    if (!onBattery)
        return QStringLiteral("AC");
    return percent >= 0 && percent <= lowBatteryPercent ? QStringLiteral("LowBattery") : QStringLiteral("Battery");
}

Policy policy(const QString &config, const QString &source)
{
    const KConfig settings(config, KConfig::NoGlobals);
    const KConfigGroup profile = settings.group(source);
    const KConfigGroup display = profile.group(QStringLiteral("Display"));
    const KConfigGroup suspend = profile.group(QStringLiteral("SuspendAndShutdown"));
    const Defaults fallback = defaults(source);

    Policy result;
    if (display.readEntry("TurnOffDisplayWhenIdle", true)) {
        const int delay = display.readEntry("TurnOffDisplayIdleTimeoutSec", -1);
        result.displayOffSeconds = delay > 0 ? delay : fallback.displayOff;
    }

    result.idleAction = suspend.readEntry("AutoSuspendAction", fallback.action);
    if (result.idleAction < 0)
        result.idleAction = fallback.action;
    const int delay = suspend.readEntry("AutoSuspendIdleTimeoutSec", -1);
    result.idleActionSeconds = result.idleAction == None ? 0 : delay > 0 ? delay : fallback.actionDelay;

    result.performance = profile.group(QStringLiteral("Performance")).readEntry("PowerProfile", QString());
    return result;
}

int lowBatteryPercent(const QString &config)
{
    const KConfig settings(config, KConfig::NoGlobals);
    return settings.group(QStringLiteral("BatteryManagement")).readEntry("BatteryLowLevel", 10);
}

bool powerDevilInstalled()
{
    const QString configured = qEnvironmentVariable("NASHI_POWERDEVIL");
    if (!configured.isEmpty())
        return QFileInfo(configured).isExecutable();
    // La session pose la variable, même vide : elle a déjà cherché
    if (qEnvironmentVariableIsSet("NASHI_POWERDEVIL"))
        return false;

    if (!QStandardPaths::findExecutable(QStringLiteral("org_kde_powerdevil")).isEmpty())
        return true;
    for (const char *candidate : {"/usr/lib/org_kde_powerdevil", "/usr/libexec/org_kde_powerdevil",
             "/usr/libexec/kf6/org_kde_powerdevil"}) {
        if (QFileInfo(QString::fromLatin1(candidate)).isExecutable())
            return true;
    }
    return false;
}
}
