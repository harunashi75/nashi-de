#include "autostartrules.h"

#include <KConfigGroup>
#include <KDesktopFile>

QSet<QString> nashiManagedAutostartIds()
{
    return {
        QStringLiteral("org.kde.plasmashell.desktop"),
        QStringLiteral("plasmashell.desktop"),
        QStringLiteral("powerdevil.desktop"),
        QStringLiteral("polkit-kde-authentication-agent-1.desktop"),
        QStringLiteral("xembedsniproxy.desktop"),
    };
}

bool autostartTargetsNashi(const KDesktopFile &file)
{
    const auto group = file.desktopGroup();
    const auto onlyShowIn = group.readXdgListEntry("OnlyShowIn");
    const auto notShowIn = group.readXdgListEntry("NotShowIn");
    // KDE figure dans XDG_CURRENT_DESKTOP pour l'intégration des applications.
    // Les entrées réservées à Plasma doivent rester dans sa session.
    return file.hasApplicationType()
        && !notShowIn.contains(QStringLiteral("Nashi"))
        && (onlyShowIn.isEmpty() || onlyShowIn.contains(QStringLiteral("Nashi")))
        && file.tryExec();
}
