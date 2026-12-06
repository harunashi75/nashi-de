#include "usbsession.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusUnixFileDescriptor>
#include <QDateTime>
#include <QFileInfo>
#include <QUrl>
#include <QtConcurrent>

#include <fcntl.h>
#include <unistd.h>

namespace {

constexpr auto UDisksService = "org.freedesktop.UDisks2";
constexpr auto BlockInterface = "org.freedesktop.UDisks2.Block";

} // namespace

QVariantList UsbSession::removableTargets(const QVariantList &drives)
{
    QVariantList result;
    for (const QVariant &entry : drives) {
        const QVariantMap drive = entry.toMap();
        const QString kind = drive.value(QStringLiteral("kind")).toString();
        if (kind != QLatin1String("usb") && kind != QLatin1String("sd"))
            continue;
        if (!drive.value(QStringLiteral("mediaAvailable")).toBool() || drive.value(QStringLiteral("system")).toBool())
            continue;
        const qulonglong size = drive.value(QStringLiteral("size")).toULongLong();
        if (size == 0)
            continue;
        QVariantMap target;
        target.insert(QStringLiteral("path"), drive.value(QStringLiteral("path")));
        target.insert(QStringLiteral("device"), drive.value(QStringLiteral("device")));
        target.insert(QStringLiteral("size"), size);
        target.insert(QStringLiteral("name"), drive.value(QStringLiteral("name")));
        result << target;
    }
    return result;
}

UsbSession::UsbSession(UDisksClient *client, QObject *parent)
    : QObject(parent)
    , m_client(client)
{
    m_timer.setInterval(250);
    connect(&m_timer, &QTimer::timeout, this, &UsbSession::tick);

    connect(m_client, &UDisksClient::drivesChanged, this, &UsbSession::updateTargets);
    connect(m_client, &UDisksClient::failed, this, [this](const QString &message) {
        if (m_state == QLatin1String("preparing") || m_formatting) {
            m_formatting = false;
            setState(QStringLiteral("failed"), message);
        }
    });
    connect(m_client, &UDisksClient::done, this, [this](const QString &message) {
        if (m_formatting) {
            m_formatting = false;
            setState(QStringLiteral("done"), message);
        }
    });
    updateTargets();
}

UsbSession::~UsbSession()
{
    m_cancel = true;
    m_watcher.waitForFinished();
}

bool UsbSession::running() const
{
    return m_state == QLatin1String("preparing") || m_state == QLatin1String("writing")
        || m_state == QLatin1String("verifying") || m_formatting;
}

void UsbSession::setState(const QString &state, const QString &message)
{
    m_state = state;
    m_message = message;
    if (state != QLatin1String("writing") && state != QLatin1String("verifying"))
        m_timer.stop();
    emit stateChanged();
}

void UsbSession::updateTargets()
{
    const QVariantList targets = removableTargets(m_client->drives());
    if (targets == m_targets)
        return;
    m_targets = targets;
    emit targetsChanged();
}

void UsbSession::chooseImage(const QString &pathOrUrl)
{
    const QString path = pathOrUrl.startsWith(QLatin1String("file:"))
        ? QUrl(pathOrUrl).toLocalFile() : pathOrUrl;
    m_image = ImageIo::inspect(path);
    emit imageChanged();
    if (m_state == QLatin1String("done") || m_state == QLatin1String("failed"))
        reset();
}

void UsbSession::clearImage()
{
    if (running())
        return;
    m_image.clear();
    emit imageChanged();
}

bool UsbSession::isTarget(const QString &drive) const
{
    for (const QVariant &target : m_targets) {
        if (target.toMap().value(QStringLiteral("path")).toString() == drive)
            return true;
    }
    return false;
}

bool UsbSession::fits(const QString &drive) const
{
    if (!hasImage())
        return false;
    return m_client->drive(drive).value(QStringLiteral("size")).toLongLong()
        >= m_image.value(QStringLiteral("size")).toLongLong();
}

void UsbSession::reset()
{
    if (running())
        return;
    m_progress = 0;
    m_speed = 0;
    m_remaining = -1;
    emit progressChanged();
    setState(QStringLiteral("idle"));
}

void UsbSession::eject()
{
    if (!m_targetPath.isEmpty())
        m_client->eject(m_targetPath);
}

void UsbSession::cancel()
{
    m_cancel = true;
}

void UsbSession::tick()
{
    const qint64 done = m_done.load();
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    m_progress = m_total > 0 ? qBound(0.0, double(done) / double(m_total), 1.0) : 0;
    if (now > m_lastTime) {
        const double instant = double(done - m_lastDone) * 1000.0 / double(now - m_lastTime);
        // Lissage : la vitesse d'un support USB est très irrégulière
        m_speed = m_speed <= 0 ? instant : m_speed * 0.8 + instant * 0.2;
    }
    m_lastDone = done;
    m_lastTime = now;
    m_remaining = m_speed > 1 ? int((m_total - done) / m_speed) : -1;
    emit progressChanged();
}

void UsbSession::openDevice(const QString &block, const QString &mode, int flags,
                            const std::function<void(int fd)> &then)
{
    QDBusMessage message = QDBusMessage::createMethodCall(QString::fromLatin1(UDisksService), block,
        QString::fromLatin1(BlockInterface), QStringLiteral("OpenDevice"));
    QVariantMap options;
    if (flags != 0)
        options.insert(QStringLiteral("flags"), flags);
    message.setArguments({ mode, options });
    message.setInteractiveAuthorizationAllowed(true);
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, then](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        QDBusPendingReply<QDBusUnixFileDescriptor> reply = *call;
        if (reply.isError() || !reply.value().isValid()) {
            const QString error = reply.isError() && reply.error().name().endsWith(QLatin1String("NotAuthorizedDismissed"))
                ? QStringLiteral("Action annulée.")
                : reply.isError() && reply.error().name().endsWith(QLatin1String("DeviceBusy"))
                    ? QStringLiteral("La clé est utilisée par un autre programme.")
                    : QStringLiteral("La clé ne peut pas être ouverte : ") + reply.error().message();
            setState(QStringLiteral("failed"), error);
            return;
        }
        // Une copie qui survit à la réponse : le thread de travail la ferme
        const int fd = ::fcntl(reply.value().fileDescriptor(), F_DUPFD_CLOEXEC, 0);
        if (fd < 0) {
            setState(QStringLiteral("failed"), QStringLiteral("La clé ne peut pas être ouverte."));
            return;
        }
        then(fd);
    });
}

void UsbSession::write(const QString &drive, bool verify)
{
    // Jamais un disque du système, quoi que demande l'interface
    if (running() || !hasImage() || !isTarget(drive))
        return;
    const QVariantMap entry = m_client->drive(drive);
    const QString block = entry.value(QStringLiteral("blockPath")).toString();
    if (block.isEmpty() || !fits(drive)) {
        setState(QStringLiteral("failed"), QStringLiteral("L'image est plus grande que la clé."));
        return;
    }
    m_targetPath = drive;
    m_verify = verify;
    m_cancel = false;
    m_progress = 0;
    m_speed = 0;
    m_remaining = -1;
    emit progressChanged();
    setState(QStringLiteral("preparing"), QStringLiteral("Démontage de la clé…"));
    m_client->unmountAll(drive, [this, block] { startWriting(block); });
}

void UsbSession::startWriting(const QString &block)
{
    if (m_state != QLatin1String("preparing"))
        return;
    openDevice(block, QStringLiteral("w"), 0, [this, block](int fd) {
        const QString source = m_image.value(QStringLiteral("path")).toString();
        m_total = m_image.value(QStringLiteral("size")).toLongLong();
        m_done = 0;
        m_lastDone = 0;
        m_lastTime = QDateTime::currentMSecsSinceEpoch();
        m_speed = 0;
        setState(QStringLiteral("writing"), QStringLiteral("Écriture de l'image…"));
        m_timer.start();
        m_watcher.disconnect(this);
        connect(&m_watcher, &QFutureWatcher<ImageIo::Result>::finished, this, [this, block] {
            finishStep(m_watcher.result(), true, block);
        });
        m_watcher.setFuture(QtConcurrent::run([this, source, fd] {
            const ImageIo::Result result = ImageIo::write(source, fd, m_cancel,
                [this](qint64 done) { m_done = done; });
            ::close(fd);
            return result;
        }));
    });
}

void UsbSession::startVerifying(const QString &block)
{
    // Lecture directe : sinon on relirait le cache, pas la clé
    openDevice(block, QStringLiteral("r"), O_DIRECT, [this, block](int fd) {
        const QString source = m_image.value(QStringLiteral("path")).toString();
        m_done = 0;
        m_lastDone = 0;
        m_lastTime = QDateTime::currentMSecsSinceEpoch();
        m_speed = 0;
        setState(QStringLiteral("verifying"), QStringLiteral("Vérification des données écrites…"));
        m_timer.start();
        m_watcher.disconnect(this);
        connect(&m_watcher, &QFutureWatcher<ImageIo::Result>::finished, this, [this, block] {
            finishStep(m_watcher.result(), false, block);
        });
        m_watcher.setFuture(QtConcurrent::run([this, source, fd] {
            const ImageIo::Result result = ImageIo::verify(source, fd, m_cancel,
                [this](qint64 done) { m_done = done; });
            ::close(fd);
            return result;
        }));
    });
}

void UsbSession::finishStep(const ImageIo::Result &result, bool wasWriting, const QString &block)
{
    m_timer.stop();
    if (result.cancelled) {
        setState(QStringLiteral("failed"), wasWriting
            ? QStringLiteral("Écriture annulée : la clé est à moitié écrite, elle doit être reformatée.")
            : QStringLiteral("Vérification annulée."));
        return;
    }
    if (!result.ok) {
        setState(QStringLiteral("failed"), result.error);
        return;
    }
    if (wasWriting && m_verify) {
        startVerifying(block);
        return;
    }
    m_progress = 1;
    emit progressChanged();
    setState(QStringLiteral("done"), m_verify
        ? QStringLiteral("Image écrite et vérifiée. Vous pouvez retirer la clé.")
        : QStringLiteral("Image écrite. Vous pouvez retirer la clé."));
    m_client->refresh();
}

void UsbSession::format(const QString &drive, const QString &table, const QString &filesystem,
                        const QString &label)
{
    if (running() || !isTarget(drive))
        return;
    m_targetPath = drive;
    m_formatting = true;
    setState(QStringLiteral("preparing"), QStringLiteral("Formatage…"));
    m_client->formatWholeDrive(drive, table, filesystem, label);
}
