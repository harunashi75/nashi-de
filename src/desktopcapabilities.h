#pragma once

#include "controls/tableclient.h"
#include "core/nashicore.h"

#include <QCoreApplication>
#include <QDate>
#include <QTimer>

class AppLauncher;
class AppControlsClient;
class AppRemote;
class TableClient;
class HomeInfo;
class LauncherSearch;
class NoteStore;

// Les capacités qui dépendent d'objets du bureau lui-même : l'agenda, le
// PDF ouvert, les archives trouvées. Le reste
// est dans Core::SystemCapabilities.
class DesktopCapabilities
{
    Q_DECLARE_TR_FUNCTIONS(DesktopCapabilities)

public:
    struct Sources {
        AppLauncher *launcher = nullptr;
        AppRemote *pdf = nullptr;
        // Les contrôles que les apps déclarent (nul : aucun)
        AppControlsClient *appControls = nullptr;
        HomeInfo *home = nullptr;
        LauncherSearch *search = nullptr;
        NoteStore *notes = nullptr;
        TableClient *table = nullptr;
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
    void registerAppControls(Core::NashiCore &core);
    // Les contrôles des apps, à jour : la capacité est réenregistrée
    void publishAppControls();
    QVariantList answerAgenda(const Intent &intent) const;
    QVariantList answerPdf(const Intent &intent) const;
    QVariantList answerExtract(const Intent &intent) const;
    ActionResult runAgenda(const Intent &intent);
    ActionResult runPdf(const Intent &intent);
    ActionResult runExtract(const Intent &intent);
    QVariantList answerNotes(const Intent &intent) const;
    QVariantList answerTable(const Intent &intent) const;
    ActionResult runTable(const Intent &intent);
    QVariantList answerEvent(const Intent &intent) const;
    QVariantList answerPhotos(const Intent &intent) const;
    ActionResult runNotes(const Intent &intent);
    ActionResult runEvent(const Intent &intent);
    ActionResult runPhotos(const Intent &intent);

    Sources m_sources;
    Core::NashiCore *m_core = nullptr;
};
