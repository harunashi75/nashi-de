#include "mediacontrol.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>

#include <memory>

namespace {
const auto Prefix = QStringLiteral("org.mpris.MediaPlayer2.");
const auto Player = QStringLiteral("org.mpris.MediaPlayer2.Player");
const auto Path = QStringLiteral("/org/mpris/MediaPlayer2");
const auto Properties = QStringLiteral("org.freedesktop.DBus.Properties");
}

MediaControl::MediaControl(QObject *parent) : QObject(parent)
{
    auto bus = QDBusConnection::sessionBus();
    bus.connect(QStringLiteral("org.freedesktop.DBus"), QStringLiteral("/org/freedesktop/DBus"),
                QStringLiteral("org.freedesktop.DBus"), QStringLiteral("NameOwnerChanged"),
                this, SLOT(serviceChanged(QString)));
    bus.connect({}, Path, Properties, QStringLiteral("PropertiesChanged"),
                this, SLOT(propertiesChanged(QString)));

    m_refresh.setSingleShot(true);
    m_refresh.setInterval(60);
    connect(&m_refresh, &QTimer::timeout, this, &MediaControl::refresh);
    m_refresh.start();
}

void MediaControl::serviceChanged(const QString &name)
{
    if (name.startsWith(Prefix))
        m_refresh.start();
}

void MediaControl::propertiesChanged(const QString &interface)
{
    if (interface == Player)
        m_refresh.start();
}

void MediaControl::refresh()
{
    const quint64 generation = ++m_generation;
    const auto bus = QDBusConnection::sessionBus();
    const auto request = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.DBus"),
        QStringLiteral("/org/freedesktop/DBus"), QStringLiteral("org.freedesktop.DBus"), QStringLiteral("ListNames"));
    auto *list = new QDBusPendingCallWatcher(bus.asyncCall(request, 1000), this);
    connect(list, &QDBusPendingCallWatcher::finished, this, [this, list, bus, generation] {
        list->deleteLater();
        if (generation != m_generation)
            return;
        auto names = list->reply().arguments().value(0).toStringList();
        names.removeIf([](const QString &name) { return !name.startsWith(Prefix); });
        if (names.isEmpty()) {
            selectPlayer({});
            return;
        }
        struct Snapshot {
            qsizetype pending;
            QMap<QString, QVariantMap> players;
        };
        auto snapshot = std::make_shared<Snapshot>();
        snapshot->pending = names.size();
        for (const auto &name : names) {
            auto message = QDBusMessage::createMethodCall(name, Path, Properties, QStringLiteral("GetAll"));
            message << Player;
            auto *query = new QDBusPendingCallWatcher(bus.asyncCall(message, 1000), this);
            connect(query, &QDBusPendingCallWatcher::finished, this, [this, query, snapshot, name, generation] {
                query->deleteLater();
                if (generation != m_generation)
                    return;
                if (!query->isError())
                    snapshot->players.insert(name, qdbus_cast<QVariantMap>(query->reply().arguments().value(0)));
                if (--snapshot->pending == 0)
                    selectPlayer(snapshot->players);
            });
        }
    });
}

void MediaControl::selectPlayer(const QMap<QString, QVariantMap> &players)
{
    const auto priority = [](const QVariantMap &properties) {
        const QString status = properties.value(QStringLiteral("PlaybackStatus")).toString();
        return status == QStringLiteral("Playing") ? 2 : status == QStringLiteral("Paused") ? 1 : 0;
    };
    QString selected = players.contains(m_service) ? m_service : QString();
    for (auto it = players.cbegin(); it != players.cend(); ++it) {
        if (selected.isEmpty() || priority(it.value()) > priority(players.value(selected)))
            selected = it.key();
    }

    QVariantMap state;
    if (!selected.isEmpty()) {
        const auto properties = players.value(selected);
        const auto metadata = qdbus_cast<QVariantMap>(properties.value(QStringLiteral("Metadata")));
        const bool playing = priority(properties) == 2;
        const bool control = properties.value(QStringLiteral("CanControl")).toBool();
        state = {
            {QStringLiteral("name"), selected.mid(Prefix.size()).section(QLatin1Char('.'), 0, 0)},
            {QStringLiteral("title"), metadata.value(QStringLiteral("xesam:title")).toString()},
            {QStringLiteral("artist"), metadata.value(QStringLiteral("xesam:artist")).toStringList().join(QStringLiteral(", "))},
            {QStringLiteral("playing"), playing},
            {QStringLiteral("canPlayPause"), control && properties.value(playing ? QStringLiteral("CanPause") : QStringLiteral("CanPlay")).toBool()},
            {QStringLiteral("canPlay"), control && properties.value(QStringLiteral("CanPlay")).toBool()},
            {QStringLiteral("canPause"), control && properties.value(QStringLiteral("CanPause")).toBool()},
            {QStringLiteral("canNext"), control && properties.value(QStringLiteral("CanGoNext")).toBool()},
            {QStringLiteral("canPrevious"), control && properties.value(QStringLiteral("CanGoPrevious")).toBool()},
            {QStringLiteral("canStop"), control && priority(properties) != 0},
        };
    }
    m_service = selected;
    if (state != m_player) {
        m_player = std::move(state);
        emit playerChanged();
    }
}

void MediaControl::call(const QString &method, const QString &capability)
{
    if (m_player.value(capability).toBool())
        QDBusConnection::sessionBus().asyncCall(QDBusMessage::createMethodCall(m_service, Path, Player, method));
}

void MediaControl::callNashi(const QString &method)
{
    if (m_player.value(QStringLiteral("name")).toString() != QStringLiteral("nashi_media"))
        return;
    QDBusConnection::sessionBus().asyncCall(QDBusMessage::createMethodCall(m_service, Path,
        QStringLiteral("org.nashi.Media"), method));
}

void MediaControl::toggleCinema() { callNashi(QStringLiteral("ToggleFullscreen")); }
void MediaControl::cycleSubtitles() { callNashi(QStringLiteral("CycleSubtitles")); }

void MediaControl::playPause() { call(QStringLiteral("PlayPause"), QStringLiteral("canPlayPause")); }
void MediaControl::play() { call(QStringLiteral("Play"), QStringLiteral("canPlay")); }
void MediaControl::pause() { call(QStringLiteral("Pause"), QStringLiteral("canPause")); }
void MediaControl::next() { call(QStringLiteral("Next"), QStringLiteral("canNext")); }
void MediaControl::previous() { call(QStringLiteral("Previous"), QStringLiteral("canPrevious")); }
void MediaControl::stop() { call(QStringLiteral("Stop"), QStringLiteral("canStop")); }
