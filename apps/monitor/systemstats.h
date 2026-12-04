#pragma once

#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QTimer>
#include <QVariantList>

// CPU, mémoire, GPU et disques lus directement dans /proc et /sys. Partagé par
// Nashi Monitor et l'indicateur de la barre du haut.
class SystemStats : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(double cpu READ cpu NOTIFY updated)
    Q_PROPERTY(double memory READ memory NOTIFY updated)
    Q_PROPERTY(double swap READ swap NOTIFY updated)
    Q_PROPERTY(double disk READ disk NOTIFY updated)
    Q_PROPERTY(double memoryUsed READ memoryUsed NOTIFY updated)
    Q_PROPERTY(double memoryTotal READ memoryTotal NOTIFY updated)
    Q_PROPERTY(double swapUsed READ swapUsed NOTIFY updated)
    Q_PROPERTY(double swapTotal READ swapTotal NOTIFY updated)
    Q_PROPERTY(double diskUsed READ diskUsed NOTIFY updated)
    Q_PROPERTY(double diskTotal READ diskTotal NOTIFY updated)
    // GPU : pilotes qui publient gpu_busy_percent (AMD)
    Q_PROPERTY(bool gpuAvailable READ gpuAvailable NOTIFY updated)
    Q_PROPERTY(double gpu READ gpu NOTIFY updated)
    Q_PROPERTY(double gpuMemoryUsed READ gpuMemoryUsed NOTIFY updated)
    Q_PROPERTY(double gpuMemoryTotal READ gpuMemoryTotal NOTIFY updated)
    Q_PROPERTY(double gpuTemperature READ gpuTemperature NOTIFY updated)
    // Par disque USB : name, activity (% du temps occupé), readRate,
    // writeRate (octets/s), used, total (volumes montés)
    Q_PROPERTY(QVariantList usbDisks READ usbDisks NOTIFY updated)

public:
    explicit SystemStats(QObject *parent = nullptr, const QString &procPath = QStringLiteral("/proc"),
        const QString &sysPath = QStringLiteral("/sys"));

    // Inactif, rien n'est lu : l'indicateur masqué ne coûte rien
    bool active() const { return m_timer.isActive(); }
    void setActive(bool active);

    // Pourcentages de 0 à 100, tailles en octets
    double cpu() const { return m_cpu; }
    double memory() const { return percent(m_memoryUsed, m_memoryTotal); }
    double swap() const { return percent(m_swapUsed, m_swapTotal); }
    double disk() const { return percent(m_diskUsed, m_diskTotal); }
    double memoryUsed() const { return m_memoryUsed; }
    double memoryTotal() const { return m_memoryTotal; }
    double swapUsed() const { return m_swapUsed; }
    double swapTotal() const { return m_swapTotal; }
    double diskUsed() const { return m_diskUsed; }
    double diskTotal() const { return m_diskTotal; }
    bool gpuAvailable() const { return m_gpuAvailable; }
    double gpu() const { return m_gpu; }
    double gpuMemoryUsed() const { return m_gpuMemoryUsed; }
    double gpuMemoryTotal() const { return m_gpuMemoryTotal; }
    double gpuTemperature() const { return m_gpuTemperature; }
    QVariantList usbDisks() const { return m_usbDisks; }

    Q_INVOKABLE void refresh();

signals:
    void activeChanged();
    void updated();

private:
    static double percent(double used, double total) { return total > 0 ? 100 * used / total : 0; }

    struct DiskCounters {
        quint64 readSectors = 0;
        quint64 writtenSectors = 0;
        quint64 busyMs = 0;
    };

    void refreshGpu();
    void refreshUsbDisks();

    QString m_procPath;
    QString m_sysPath;
    bool m_gpuAvailable = false;
    double m_gpu = 0;
    double m_gpuMemoryUsed = 0;
    double m_gpuMemoryTotal = 0;
    double m_gpuTemperature = 0;
    QVariantList m_usbDisks;
    QHash<QString, DiskCounters> m_diskCounters;
    QElapsedTimer m_diskClock;
    QTimer m_timer;
    quint64 m_lastTotal = 0;
    quint64 m_lastIdle = 0;
    double m_cpu = 0;
    double m_memoryUsed = 0;
    double m_memoryTotal = 0;
    double m_swapUsed = 0;
    double m_swapTotal = 0;
    double m_diskUsed = 0;
    double m_diskTotal = 0;
};
