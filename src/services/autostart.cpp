#include "autostart.h"

#include <KConfig>
#include <KConfigGroup>
#include <KDesktopFile>
#include <KIO/ApplicationLauncherJob>
#include <KService>

#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QMap>
#include <QSet>
#include <QStandardPaths>

namespace
{
bool appliesToNashi(const KDesktopFile &file)
{
    const auto group = file.desktopGroup();
    const auto onlyShowIn = group.readXdgListEntry("OnlyShowIn");
    const auto notShowIn = group.readXdgListEntry("NotShowIn");
    // KDE figure dans XDG_CURRENT_DESKTOP pour l'intégration des applications.
    // Les entrées réservées à Plasma doivent rester dans sa session.
    return file.hasApplicationType()
        && !group.readEntry("Hidden", false)
        && !notShowIn.contains(QStringLiteral("Nashi"))
        && (onlyShowIn.isEmpty() || onlyShowIn.contains(QStringLiteral("Nashi")))
        && file.tryExec();
}
}

void startSessionApplications(QObject *parent)
{
    // Le compositeur et les services démarrés par Nashi ont déjà leur cycle de vie.
    QSet<QString> seen = {
        QStringLiteral("org.kde.plasmashell.desktop"),
        QStringLiteral("plasmashell.desktop"),
        QStringLiteral("powerdevil.desktop"),
        QStringLiteral("polkit-kde-authentication-agent-1.desktop"),
        QStringLiteral("xembedsniproxy.desktop"),
    };

    const KConfig kwinConfig(QStringLiteral("kwinrc"));
    const QFileInfo inputMethod(kwinConfig.group("Wayland").readEntry("InputMethod", QString{}));
    if (!inputMethod.fileName().isEmpty())
        seen.insert(inputMethod.fileName());

    // Ordre de Plasma : phase 0 (services de base, comme pam_kwallet_init
    // qui déverrouille le portefeuille) avant les applications.
    QMap<int, QList<KService::Ptr>> phases;

    const auto configDirs = QStandardPaths::standardLocations(QStandardPaths::GenericConfigLocation);
    for (const QString &configDir : configDirs) {
        const QDir autostartDir(QDir(configDir).filePath(QStringLiteral("autostart")));
        const auto entries = autostartDir.entryInfoList({ QStringLiteral("*.desktop") }, QDir::Files);
        for (const QFileInfo &entry : entries) {
            const auto id = entry.fileName();
            if (seen.contains(id))
                continue;

            // Une entrée personnelle masquée remplace aussi l'entrée système.
            seen.insert(id);
            const QString path = entry.absoluteFilePath();
            const KDesktopFile file(path);
            if (!appliesToNashi(file))
                continue;

            const auto service = KService::Ptr(new KService(path));
            if (!service->isValid())
                continue;

            const int phase = file.desktopGroup().readEntry("X-KDE-autostart-phase", 2);
            phases[qBound(0, phase, 2)].append(service);
        }
    }

    for (const auto &services : std::as_const(phases)) {
        for (const auto &service : services) {
            auto *job = new KIO::ApplicationLauncherJob(service, parent);
            const QString id = service->entryPath();
            QObject::connect(job, &KJob::result, parent, [job, id]() {
                if (job->error())
                    qWarning() << "Nashi Autostart:" << id << job->errorText();
            });
            job->start();
        }
    }
}
