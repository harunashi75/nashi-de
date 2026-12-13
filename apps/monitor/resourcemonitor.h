#pragma once

#include <QElapsedTimer>
#include <QHash>
#include <QList>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

// Les ressources de la machine avec leur historique, pour l'onglet
// Performances du Moniteur : processeur (par cœur), mémoire, disques,
// interfaces réseau et GPU, lus dans /proc et /sys.
//
// « resources » est une liste de tables. Clés communes : id, kind
// (cpu, memory, disk, network, gpu), title, name, value (0-100, ou
// débit en octets/s pour le réseau), history et history2 (derniers
// échantillons, du plus ancien au plus récent), fixedScale (vrai :
// les graphes vont de 0 à 100 ; faux : échelle automatique).
// Les autres clés dépendent du genre (voir les refresh*).
class ResourceMonitor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(int interval READ interval WRITE setInterval NOTIFY intervalChanged)
    Q_PROPERTY(int historyLength READ historyLength CONSTANT)
    Q_PROPERTY(QVariantList resources READ resources NOTIFY updated)

public:
    explicit ResourceMonitor(QObject *parent = nullptr, const QString &procPath = QStringLiteral("/proc"),
        const QString &sysPath = QStringLiteral("/sys"), const QString &pciIdsPath = {});

    bool active() const { return m_timer.isActive(); }
    void setActive(bool active);
    int interval() const { return m_timer.interval(); }
    void setInterval(int milliseconds);
    static constexpr int historyLength() { return HistoryLength; }
    QVariantList resources() const { return m_resources; }

    Q_INVOKABLE void refresh();

signals:
    void activeChanged();
    void intervalChanged();
    void updated();

private:
    static constexpr int HistoryLength = 60;

    using History = QList<double>;

    struct CpuCounters {
        quint64 total = 0;
        quint64 idle = 0;
    };

    struct DiskCounters {
        quint64 reads = 0;
        quint64 writes = 0;
        quint64 readSectors = 0;
        quint64 writtenSectors = 0;
        quint64 readMs = 0;
        quint64 writeMs = 0;
        quint64 busyMs = 0;
    };

    struct NetCounters {
        quint64 received = 0;
        quint64 sent = 0;
    };

    // Dernières mesures d'une ressource
    struct Series {
        History main;
        History second;
        History third;
    };

    static void push(History *history, double value);
    static QVariantList list(const History &history);

    void loadCpuInfo();
    QVariantMap refreshCpu(double elapsed);
    QVariantMap refreshMemory();
    void refreshDisks(double elapsed, QVariantList *out);
    void refreshNetworks(double elapsed, QVariantList *out);
    void refreshGpus(QVariantList *out);
    QString gpuName(const QString &device) const;
    QString readGpuName(const QString &device) const;
    double cpuTemperature() const;

    QString m_procPath;
    QString m_sysPath;
    QString m_pciIdsPath;
    QTimer m_timer;
    QElapsedTimer m_clock;
    QVariantList m_resources;

    QVariantMap m_cpuInfo;
    bool m_cpuInfoLoaded = false;
    CpuCounters m_cpuTotal;
    QList<CpuCounters> m_cores;
    QHash<QString, Series> m_series;
    QList<History> m_coreHistory;
    QHash<QString, DiskCounters> m_diskCounters;
    QHash<QString, NetCounters> m_netCounters;
    // Noms lus une fois dans pci.ids, par carte
    mutable QHash<QString, QString> m_gpuNames;
};
