#pragma once

#include "core/nashicore.h"

#include <QCoreApplication>

class AppLauncher;
class AppRemote;
class BusyProcess;
class HomeInfo;
class LauncherSearch;

// Les capacités qui dépendent d'objets du bureau lui-même : l'agenda, le
// processus le plus gourmand, le PDF ouvert, les archives trouvées. Le reste
// est dans Core::SystemCapabilities.
class DesktopCapabilities
{
    Q_DECLARE_TR_FUNCTIONS(DesktopCapabilities)

public:
    struct Sources {
        AppLauncher *launcher = nullptr;
        AppRemote *pdf = nullptr;
        BusyProcess *busy = nullptr;
        HomeInfo *home = nullptr;
        LauncherSearch *search = nullptr;
    };

    explicit DesktopCapabilities(const Sources &sources);

    void registerIn(Core::NashiCore &core);

    static bool isArchive(const QString &name);

private:
    QVariantList answerAgenda(const Intent &intent) const;
    QVariantList answerSystem(const Intent &intent) const;
    QVariantList answerPdf(const Intent &intent) const;
    QVariantList answerExtract(const Intent &intent) const;
    ActionResult runAgenda(const Intent &intent);
    ActionResult runSystem(const Intent &intent);
    ActionResult runPdf(const Intent &intent);
    ActionResult runExtract(const Intent &intent);

    Sources m_sources;
};
