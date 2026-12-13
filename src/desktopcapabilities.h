#pragma once

#include "core/nashicore.h"

#include <QCoreApplication>
#include <QDate>
#include <QTimer>

class AppLauncher;
class AppRemote;
class BusyProcess;
class HomeInfo;
class LauncherSearch;
class NoteStore;
class SystemStats;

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
        // Processeur, mémoire, température : le contrôle « la machine »
        SystemStats *stats = nullptr;
        HomeInfo *home = nullptr;
        LauncherSearch *search = nullptr;
        NoteStore *notes = nullptr;
    };

    explicit DesktopCapabilities(const Sources &sources);

    void registerIn(Core::NashiCore &core);

    static bool isArchive(const QString &name);

    // « demain à 14h dentiste » : le titre, la date (aaaa-MM-jj) et l'heure
    // (HH:mm, vide : toute la journée). Le titre est vide si rien ne reste.
    struct EventDraft {
        QString title;
        QDate date;
        QString time;
    };
    static EventDraft parseEvent(const QString &text, const QDate &today);

private:
    QVariantList answerAgenda(const Intent &intent) const;
    QVariantList answerSystem(const Intent &intent) const;
    QVariantList machineParts() const;
    QVariantList answerPdf(const Intent &intent) const;
    QVariantList answerExtract(const Intent &intent) const;
    ActionResult runAgenda(const Intent &intent);
    ActionResult runSystem(const Intent &intent);
    ActionResult runPdf(const Intent &intent);
    ActionResult runExtract(const Intent &intent);
    QVariantList answerNotes(const Intent &intent) const;
    QVariantList answerEvent(const Intent &intent) const;
    QVariantList answerPhotos(const Intent &intent) const;
    ActionResult runNotes(const Intent &intent);
    ActionResult runEvent(const Intent &intent);
    ActionResult runPhotos(const Intent &intent);

    Sources m_sources;
    Core::NashiCore *m_core = nullptr;
    // Arrête la mesure quand le contrôle « la machine » a disparu
    QTimer m_measuring;
};
