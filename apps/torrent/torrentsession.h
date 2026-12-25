#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QSortFilterProxyModel>
#include <QStringList>
#include <QTimer>
#include <QUrl>

#include <libtorrent/session.hpp>
#include <libtorrent/torrent_handle.hpp>

#include <memory>
#include <vector>

// Les transferts d'un même moment : ce qui descend, ce qui attend, ce qui est
// arrivé (le dernier arrivé d'abord)
class TorrentStage : public QSortFilterProxyModel
{
public:
    TorrentStage(int stage, QAbstractItemModel *source, QObject *parent);

protected:
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override;
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

private:
    int m_stage;
};

// Les transferts, tenus par libtorrent. Chacun est décrit par un fichier de
// reprise dans `stateDir`, relu au démarrage.
class TorrentSession : public QAbstractListModel
{
    Q_OBJECT

    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int activeCount READ activeCount NOTIFY statsChanged)
    Q_PROPERTY(double downloadRate READ downloadRate NOTIFY statsChanged)
    Q_PROPERTY(double uploadRate READ uploadRate NOTIFY statsChanged)
    Q_PROPERTY(QString savePath READ savePath WRITE setSavePath NOTIFY savePathChanged)
    // Continuer à envoyer aux autres une fois le téléchargement terminé
    Q_PROPERTY(bool seedAfter READ seedAfter WRITE setSeedAfter NOTIFY seedAfterChanged)
    Q_PROPERTY(QAbstractItemModel *underway READ underway CONSTANT)
    Q_PROPERTY(QAbstractItemModel *waiting READ waiting CONSTANT)
    Q_PROPERTY(QAbstractItemModel *arrived READ arrived CONSTANT)

public:
    // Une erreur reste « en route » : c'est là qu'on la voit
    enum Stage { Underway, Waiting, Arrived };

    enum Role {
        IdRole = Qt::UserRole + 1,
        NameRole,
        // « metadata », « checking », « downloading », « seeding », « paused »,
        // « done » ou « error »
        StateRole,
        PausedRole,
        FinishedRole,
        ProgressRole,
        SizeRole,
        DoneRole,
        DownRateRole,
        UpRateRole,
        PeersRole,
        FolderRole,
        ErrorRole,
        // Quand il est arrivé ; invalide si on ne le sait pas
        FinishedAtRole,
        StageRole,
    };

    struct Options {
        QString stateDir;
        QString savePath;
        QString listenInterfaces = QStringLiteral("0.0.0.0:6881,[::]:6881");
        // DHT, découverte locale, ouverture de port : coupés dans les tests
        bool discovery = true;
    };

    explicit TorrentSession(const Options &options, QObject *parent = nullptr);
    ~TorrentSession() override;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_items.size()); }
    int activeCount() const;
    double downloadRate() const;
    double uploadRate() const;
    QString savePath() const { return m_savePath; }
    void setSavePath(const QString &path);
    bool seedAfter() const { return m_seedAfter; }
    void setSeedAfter(bool seed);

    QAbstractItemModel *underway() { return &m_underway; }
    QAbstractItemModel *waiting() { return &m_waiting; }
    QAbstractItemModel *arrived() { return &m_arrived; }

    // Lien magnet, chemin ou URL « file: » d'un .torrent. Renvoie une erreur
    // à montrer, ou une chaîne vide.
    Q_INVOKABLE QString add(const QString &source);
    // Nom à montrer avant d'ajouter un lien ou un fichier venu d'ailleurs
    Q_INVOKABLE QString describe(const QString &source) const;
    Q_INVOKABLE void setPaused(int id, bool paused);
    Q_INVOKABLE void pauseAll();
    Q_INVOKABLE void resumeAll();
    Q_INVOKABLE void remove(int id, bool deleteFiles);
    Q_INVOKABLE void openFolder(int id) const;
    Q_INVOKABLE QString formatSize(double bytes) const;

    // Les transferts en JSON, pour le bureau : name, state, progress, rate
    QString summary() const;

    int listenPort() const;
    void connectPeer(int id, const QString &address, int port);
    // Écrit les fichiers de reprise avant de quitter
    void shutdown();

signals:
    void countChanged();
    void statsChanged();
    void savePathChanged();
    void seedAfterChanged();
    void finished(const QString &name);

private:
    struct Item {
        int id = 0;
        lt::torrent_handle handle;
        QString resumeFile;
        QString name;
        QString state;
        QString error;
        QString folder;
        bool paused = false;
        bool finished = false;
        double progress = 0;
        qint64 size = 0;
        qint64 done = 0;
        int downRate = 0;
        int upRate = 0;
        int peers = 0;
        QDateTime finishedAt;
    };

    bool insert(lt::add_torrent_params params, const QString &resumeFile, QString *error);
    int row(int id) const;
    int row(const lt::torrent_handle &handle) const;
    static void read(Item &item);
    static Stage stage(const Item &item);
    void refresh();
    void handleAlerts();
    void requestSave(const lt::torrent_handle &handle);
    void restore();

    std::unique_ptr<lt::session> m_session;
    std::vector<Item> m_items;
    QString m_stateDir;
    QString m_savePath;
    bool m_seedAfter = false;
    bool m_closed = false;
    int m_nextId = 1;
    int m_ticks = 0;
    int m_pendingSaves = 0;
    QTimer m_timer;
    TorrentStage m_underway{Underway, this, this};
    TorrentStage m_waiting{Waiting, this, this};
    TorrentStage m_arrived{Arrived, this, this};
};
