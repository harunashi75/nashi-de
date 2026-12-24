#pragma once

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusServiceWatcher>
#include <QObject>
#include <QVariantList>

#include <optional>

// Les transferts de Nashi Torrent (D-Bus org.nashi.Torrent), pour
// DeviceCapabilities. La réponse doit être là quand la barre demande, et le
// bureau ne doit jamais attendre : il en garde une copie, relue quand Torrent
// annonce un changement. Torrent n'est jamais lancé pour ça.
class TorrentClient : public QObject
{
    Q_OBJECT

public:
    explicit TorrentClient(const QDBusConnection &bus = QDBusConnection::sessionBus(), QObject *parent = nullptr);

    // { name, state, progress, rate } ; rien : Torrent n'est pas ouvert
    std::optional<QVariantList> transfers() const { return m_transfers; }
    void pause(bool paused);

signals:
    void changed();

private slots:
    void refresh();

private:
    QDBusMessage method(const QString &name) const;

    QDBusConnection m_bus;
    QDBusServiceWatcher m_watcher;
    std::optional<QVariantList> m_transfers;
};
