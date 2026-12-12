#pragma once

#include "core/nashicore.h"

#include <QCoreApplication>
#include <QVariantList>

#include <functional>
#include <optional>

// Les disques, les clés USB et les transferts de Nashi Torrent. Les données
// et les actions arrivent par des fonctions : les tests n'ont besoin ni
// d'UDisks ni de Torrent.
class DeviceCapabilities
{
    Q_DECLARE_TR_FUNCTIONS(DeviceCapabilities)

public:
    struct Sources {
        // Comme UDisksClient::drives
        std::function<QVariantList()> drives;
        std::function<void()> refreshDrives;
        // powerOff : un disque externe s'éteint, une clé s'éjecte
        std::function<void(const QString &drive, bool powerOff)> eject;
        // Les transferts { name, state, progress, rate } ; rien : Torrent
        // n'est pas ouvert
        std::function<std::optional<QVariantList>()> transfers;
        std::function<void(bool paused)> pauseTransfers;
    };

    explicit DeviceCapabilities(const Sources &sources);

    void registerIn(Core::NashiCore &core);

private:
    // Les supports qu'on peut retirer : { path, name, powerOff, free, total }
    QVariantList removable() const;
    QVariantList removableNamed(const QString &value) const;
    QVariantList answerDisks() const;
    ActionResult runEject(const Intent &intent);
    QVariantList answerTorrents() const;
    ActionResult runPause(bool paused);

    Sources m_sources;
};
