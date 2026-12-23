#pragma once

#include <QAbstractListModel>
#include <QElapsedTimer>
#include <QHash>
#include <QSet>
#include <QTimer>
#include <QVariantList>

// Processus de la machine, relus dans /proc. Les lignes gardent leur
// place d'une lecture à l'autre : la liste ne saute pas en défilant.
//
// Regroupés (« grouped »), les processus du même programme forment une
// ligne dépliable, comme les applications de Mission Center.
class ProcessModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(int interval READ interval WRITE setInterval NOTIFY intervalChanged)
    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged)
    Q_PROPERTY(QString sortKey READ sortKey WRITE setSortKey NOTIFY sortChanged)
    Q_PROPERTY(bool sortDescending READ sortDescending NOTIFY sortChanged)
    Q_PROPERTY(bool grouped READ grouped WRITE setGrouped NOTIFY groupedChanged)
    Q_PROPERTY(bool onlyMine READ onlyMine WRITE setOnlyMine NOTIFY onlyMineChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int processCount READ processCount NOTIFY countChanged)
    Q_PROPERTY(double totalCpu READ totalCpu NOTIFY totalsChanged)
    Q_PROPERTY(double totalMemory READ totalMemory NOTIFY totalsChanged)
    Q_PROPERTY(double totalDisk READ totalDisk NOTIFY totalsChanged)

public:
    enum Role {
        KeyRole = Qt::UserRole + 1, PidRole, NameRole, UserRole, StateRole, ThreadsRole, CpuRole,
        MemoryRole, DiskRole, CommandRole, CountRole, DepthRole, ExpandedRole, OwnRole
    };

    struct Process {
        int pid = 0;
        int parent = 0;
        QString name;
        QString user;
        QString command;
        QChar state;
        uint uid = 0;
        int threads = 1;
        double cpu = 0;       // % de la machine entière
        double memory = 0;    // octets résidents
        double diskRead = 0;  // octets/s
        double diskWrite = 0;
        quint64 ticks = 0;
        quint64 startTime = 0;
        quint64 readBytes = 0;
        quint64 writtenBytes = 0;
    };

    // Une ligne : un processus, ou un programme (pid 0) qui en regroupe plusieurs
    struct Row {
        QString key;
        Process process;
        int count = 1;
        int depth = 0;
        bool expanded = false;
    };

    explicit ProcessModel(QObject *parent = nullptr, const QString &procPath = QStringLiteral("/proc"));

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool active() const { return m_timer.isActive(); }
    void setActive(bool active);
    int interval() const { return m_timer.interval(); }
    void setInterval(int milliseconds);
    QString filter() const { return m_filter; }
    void setFilter(const QString &filter);
    // "cpu", "memory", "disk", "name", "user", "pid", "threads"
    QString sortKey() const { return m_sortKey; }
    void setSortKey(const QString &key);
    bool sortDescending() const { return m_descending; }
    bool grouped() const { return m_grouped; }
    void setGrouped(bool grouped);
    bool onlyMine() const { return m_onlyMine; }
    void setOnlyMine(bool onlyMine);
    int count() const { return m_rows.size(); }
    int processCount() const { return m_processes.size(); }
    double totalCpu() const { return m_totalCpu; }
    double totalMemory() const { return m_totalMemory; }
    double totalDisk() const { return m_totalDisk; }

    Q_INVOKABLE void refresh();
    // Pour la vue Orbite : les programmes les plus gourmands, tous processus
    // réunis ; { key, name, cpu, memory, count, own, stopped }
    Q_INVOKABLE QVariantList cells(int count) const;
    // Trier sur cette colonne ; la même colonne inverse l'ordre
    Q_INVOKABLE void sortBy(const QString &key);
    Q_INVOKABLE void toggleExpanded(const QString &key);
    // Action sur la ligne (tous ses processus si c'est un programme) :
    // "term", "kill", "stop" ou "cont". Vrai si tout a réussi. Un PID
    // n'est visé que s'il désigne encore le processus listé.
    Q_INVOKABLE bool send(const QString &key, const QString &action);
    Q_INVOKABLE bool terminate(int pid) { return send(QStringLiteral("p:") + QString::number(pid), QStringLiteral("term")); }

    static bool parseStat(const QByteArray &stat, Process *process);

signals:
    void activeChanged();
    void intervalChanged();
    void filterChanged();
    void sortChanged();
    void groupedChanged();
    void onlyMineChanged();
    void countChanged();
    void totalsChanged();

private:
    void rebuild();
    bool lessThan(const Process &a, const Process &b) const;
    QString userName(uint uid);

    QString m_procPath;
    QString m_filter;
    QString m_sortKey = QStringLiteral("cpu");
    bool m_descending = true;
    bool m_grouped = false;
    bool m_onlyMine = false;
    QTimer m_timer;
    QElapsedTimer m_clock;
    QHash<int, Process> m_processes;
    QHash<uint, QString> m_users;
    QSet<QString> m_expanded;
    QList<Row> m_rows;
    quint64 m_lastCpuTotal = 0;
    double m_totalCpu = 0;
    double m_totalMemory = 0;
    double m_totalDisk = 0;
};
