#pragma once

#include <QObject>
#include <QTimer>

// CPU, mémoire et disque lus directement dans /proc. Partagé par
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

public:
    explicit SystemStats(QObject *parent = nullptr, const QString &procPath = QStringLiteral("/proc"));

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

    Q_INVOKABLE void refresh();

signals:
    void activeChanged();
    void updated();

private:
    static double percent(double used, double total) { return total > 0 ? 100 * used / total : 0; }

    QString m_procPath;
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
