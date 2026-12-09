#include "mpris.h"

#include <QCoreApplication>
#include <QDBusAbstractAdaptor>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QFile>

namespace {

const auto Path = QStringLiteral("/org/mpris/MediaPlayer2");
const auto PlayerInterface = QStringLiteral("org.mpris.MediaPlayer2.Player");

QDBusMessage screenSaver(const QString &method)
{
    return QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.ScreenSaver"),
        QStringLiteral("/org/freedesktop/ScreenSaver"), QStringLiteral("org.freedesktop.ScreenSaver"), method);
}

class RootAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2")
    Q_PROPERTY(bool CanQuit READ yes)
    Q_PROPERTY(bool CanRaise READ yes)
    Q_PROPERTY(bool HasTrackList READ no)
    Q_PROPERTY(QString Identity READ identity)
    Q_PROPERTY(QString DesktopEntry READ desktopEntry)
    Q_PROPERTY(QStringList SupportedUriSchemes READ schemes)
    Q_PROPERTY(QStringList SupportedMimeTypes READ mimeTypes)

public:
    explicit RootAdaptor(Mpris *player) : QDBusAbstractAdaptor(player), m_player(player) {}

    bool yes() const { return true; }
    bool no() const { return false; }
    QString identity() const { return QStringLiteral("Nashi Media"); }
    QString desktopEntry() const { return QStringLiteral("org.nashi.Media"); }
    QStringList schemes() const { return { QStringLiteral("file") }; }
    QStringList mimeTypes() const { return {}; }

public slots:
    void Raise() { emit m_player->raiseRequested(); }
    void Quit() { emit m_player->quitRequested(); }

private:
    Mpris *m_player;
};

class PlayerAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2.Player")
    Q_PROPERTY(QString PlaybackStatus READ status)
    Q_PROPERTY(QVariantMap Metadata READ metadata)
    Q_PROPERTY(qlonglong Position READ position)
    Q_PROPERTY(double Volume READ volume WRITE setVolume)
    Q_PROPERTY(double Rate READ rate)
    Q_PROPERTY(double MinimumRate READ rate)
    Q_PROPERTY(double MaximumRate READ rate)
    Q_PROPERTY(bool CanGoNext READ canSkip)
    Q_PROPERTY(bool CanGoPrevious READ canSkip)
    Q_PROPERTY(bool CanPlay READ hasMedia)
    Q_PROPERTY(bool CanPause READ hasMedia)
    Q_PROPERTY(bool CanSeek READ hasMedia)
    Q_PROPERTY(bool CanControl READ canControl)

public:
    explicit PlayerAdaptor(Mpris *player) : QDBusAbstractAdaptor(player), m_player(player)
    {
        connect(player, &Mpris::positionJumped, this, &PlayerAdaptor::Seeked);
    }

    QString status() const { return m_player->status(); }
    QVariantMap metadata() const { return m_player->metadata(); }
    qlonglong position() const { return m_player->position() * 1000; }
    double volume() const { return m_player->volume(); }
    void setVolume(double volume) { emit m_player->volumeRequested(qBound(0.0, volume, 1.0)); }
    double rate() const { return 1.0; }
    bool canSkip() const { return m_player->canSkip(); }
    bool hasMedia() const { return m_player->hasMedia(); }
    bool canControl() const { return true; }

public slots:
    void Play() { emit m_player->playRequested(); }
    void Pause() { emit m_player->pauseRequested(); }
    void PlayPause() { emit m_player->playPauseRequested(); }
    void Stop() { emit m_player->stopRequested(); }
    void Next() { emit m_player->nextRequested(); }
    void Previous() { emit m_player->previousRequested(); }
    // Les temps MPRIS sont en microsecondes
    void Seek(qlonglong offset) { emit m_player->seekRequested(qMax(0LL, m_player->position() + offset / 1000)); }
    void SetPosition(const QDBusObjectPath &track, qlonglong position)
    {
        if (track.path() == m_player->trackId() && position >= 0)
            emit m_player->seekRequested(position / 1000);
    }
    void OpenUri(const QString &uri) { emit m_player->openRequested(QUrl(uri)); }

signals:
    void Seeked(qlonglong Position);

private:
    Mpris *m_player;
};

// Ce que MPRIS ne sait pas faire : plein écran et sous-titres
class NashiAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.nashi.Media")

public:
    explicit NashiAdaptor(Mpris *player) : QDBusAbstractAdaptor(player), m_player(player) {}

public slots:
    void ToggleFullscreen() { emit m_player->fullscreenToggleRequested(); }
    void CycleSubtitles() { emit m_player->subtitlesCycleRequested(); }

private:
    Mpris *m_player;
};

}

Mpris::Mpris(QObject *parent) : QObject(parent)
{
    new RootAdaptor(this);
    new PlayerAdaptor(this);
    new NashiAdaptor(this);

    auto bus = QDBusConnection::sessionBus();
    bus.registerObject(Path, this, QDBusConnection::ExportAdaptors);
    const QString service = QStringLiteral("org.mpris.MediaPlayer2.nashi_media");
    // Une deuxième fenêtre prend un nom propre à son processus
    if (!bus.registerService(service))
        bus.registerService(service + QStringLiteral(".instance%1").arg(QCoreApplication::applicationPid()));

    connect(this, &Mpris::statusChanged, this, [this] { changed({ "PlaybackStatus" }); });
    connect(this, &Mpris::metadataChanged, this, [this] { changed({ "Metadata" }); });
    connect(this, &Mpris::volumeChanged, this, [this] { changed({ "Volume" }); });
    connect(this, &Mpris::capabilitiesChanged, this, [this] {
        changed({ "CanGoNext", "CanGoPrevious", "CanPlay", "CanPause", "CanSeek" });
    });
}

void Mpris::changed(const QStringList &names)
{
    const QObject *adaptor = findChild<PlayerAdaptor *>();
    QVariantMap values;
    for (const QString &name : names)
        values.insert(name, adaptor->property(name.toLatin1().constData()));

    auto signal = QDBusMessage::createSignal(Path,
        QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("PropertiesChanged"));
    signal << PlayerInterface << values << QStringList();
    QDBusConnection::sessionBus().send(signal);
}

QString Mpris::trackId() const
{
    return m_url.isEmpty() ? QStringLiteral("/org/mpris/MediaPlayer2/TrackList/NoTrack")
        : QStringLiteral("/org/nashi/Media/track/%1").arg(qHash(m_url));
}

QVariantMap Mpris::metadata() const
{
    QVariantMap map { { QStringLiteral("mpris:trackid"), QVariant::fromValue(QDBusObjectPath(trackId())) } };
    if (m_url.isEmpty())
        return map;
    map.insert(QStringLiteral("xesam:url"), m_url.toString(QUrl::FullyEncoded));
    map.insert(QStringLiteral("xesam:title"), m_title);
    if (!m_artist.isEmpty())
        map.insert(QStringLiteral("xesam:artist"), QStringList { m_artist });
    if (!m_coverUrl.isEmpty())
        map.insert(QStringLiteral("mpris:artUrl"), m_coverUrl.toString(QUrl::FullyEncoded));
    if (m_duration > 0)
        map.insert(QStringLiteral("mpris:length"), m_duration * 1000);
    return map;
}

void Mpris::setCover(const QVariant &cover)
{
    const QImage image = cover.value<QImage>();
    if (image == m_cover)
        return;
    m_cover = image;
    if (!m_coverUrl.isEmpty())
        QFile::remove(m_coverUrl.toLocalFile());
    m_coverUrl.clear();
    // Un nom neuf à chaque fois : les images sont mises en cache par adresse
    const QString file = m_coverDir.filePath(QStringLiteral("cover-%1.png").arg(++m_coverCount));
    if (!image.isNull() && image.save(file))
        m_coverUrl = QUrl::fromLocalFile(file);
    emit coverChanged();
    emit metadataChanged();
}

void Mpris::seeked(qint64 position)
{
    emit positionJumped(position * 1000);
}

void Mpris::setKeepAwake(bool awake)
{
    if (awake == m_keepAwake)
        return;
    m_keepAwake = awake;
    emit keepAwakeChanged();

    auto bus = QDBusConnection::sessionBus();
    if (!awake) {
        // Cookie pas encore reçu : la réponse le libérera
        if (m_inhibitCookie) {
            bus.asyncCall(screenSaver(QStringLiteral("UnInhibit")) << m_inhibitCookie);
            m_inhibitCookie = 0;
        }
        return;
    }

    auto request = screenSaver(QStringLiteral("Inhibit"));
    request << QStringLiteral("Nashi Media") << Mpris::tr("Lecture d'une vidéo");
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(request), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        const QDBusPendingReply<uint> reply = *watcher;
        if (reply.isError())
            return;
        if (m_keepAwake && !m_inhibitCookie)
            m_inhibitCookie = reply.value();
        else
            QDBusConnection::sessionBus().asyncCall(screenSaver(QStringLiteral("UnInhibit")) << reply.value());
    });
}

#include "mpris.moc"
