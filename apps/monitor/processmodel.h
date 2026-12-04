#pragma once

#include <QAbstractListModel>
#include <QHash>
#include <QTimer>

// Processus de la session, relus dans /proc. Les lignes gardent leur
// place d'une lecture à l'autre : la liste ne saute pas en défilant.
class ProcessModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged)
    Q_PROPERTY(QString sortKey READ sortKey WRITE setSortKey NOTIFY sortKeyChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role { PidRole = Qt::UserRole + 1, NameRole, CpuRole, MemoryRole };

    struct Process {
        int pid = 0;
        QString name;
        double cpu = 0;     // % de la machine entière
        double memory = 0;  // octets résidents
        quint64 ticks = 0;
        quint64 startTime = 0;
    };

    explicit ProcessModel(QObject *parent = nullptr, const QString &procPath = QStringLiteral("/proc"));

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool active() const { return m_timer.isActive(); }
    void setActive(bool active);
    QString filter() const { return m_filter; }
    void setFilter(const QString &filter);
    QString sortKey() const { return m_sortKey; }
    void setSortKey(const QString &key); // "cpu", "memory", "name"
    int count() const { return m_rows.size(); }

    Q_INVOKABLE void refresh();
    // SIGTERM, seulement si le PID désigne encore le processus listé
    Q_INVOKABLE bool terminate(int pid);

    static bool parseStat(const QByteArray &stat, Process *process);

signals:
    void activeChanged();
    void filterChanged();
    void sortKeyChanged();
    void countChanged();

private:
    void rebuild();

    QString m_procPath;
    QString m_filter;
    QString m_sortKey = QStringLiteral("cpu");
    QTimer m_timer;
    QHash<int, Process> m_processes;
    QList<Process> m_rows;
    quint64 m_lastCpuTotal = 0;
};
