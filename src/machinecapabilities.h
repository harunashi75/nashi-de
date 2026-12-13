#pragma once

#include "core/nashicore.h"

#include <QCoreApplication>
#include <QTimer>

class BusyProcess;
class ResourceMonitor;

// « la machine » et ce qui remplace Nashi Monitor (design/calme/apps.html) :
// un contrôle éphémère pour l'ensemble — un mot (« calme », « occupée »),
// puis une ligne par ressource — et un contrôle de détail derrière chaque
// ligne : processeur, mémoire, GPU, disques, débit, programmes. Tout se
// mesure seulement le temps qu'un de ces contrôles est montré.
class MachineCapabilities
{
    Q_DECLARE_TR_FUNCTIONS(MachineCapabilities)

public:
    struct Sources {
        // Les programmes de l'utilisateur, et leur arrêt
        BusyProcess *busy = nullptr;
        // Processeur, mémoire, disques, réseau et GPU (/proc et /sys)
        ResourceMonitor *resources = nullptr;
    };

    explicit MachineCapabilities(const Sources &sources);

    void registerIn(Core::NashiCore &core);

    // Les parties d'un contrôle (« machine », « processeur »…), vides pour
    // un autre nom ; publiques pour les tests
    QVariantList parts(const QString &name) const;

    // « 1,2 Go », « 340 Mo » ; un débit ajoute « /s »
    static QString size(double bytes);
    static QString rate(double bytesPerSecond);
    // « 6,1 sur 16 Go » : l'unité de l'ensemble, écrite une fois
    static QString portion(double used, double total);

private:
    QVariantMap resource(const QString &kind) const;
    QVariantList resources(const QString &kind) const;

    QVariantList overview() const;
    QVariantList processor() const;
    QVariantList memory() const;
    QVariantList gpus() const;
    QVariantList disks() const;
    QVariantList network() const;
    QVariantList programs() const;

    void measure();

    Sources m_sources;
    Core::NashiCore *m_core = nullptr;
    // Arrête la mesure quand les contrôles ont disparu
    QTimer m_measuring;
};
