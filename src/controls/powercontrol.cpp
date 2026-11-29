#include "powercontrol.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QSharedPointer>

namespace
{
constexpr auto LogindService = "org.freedesktop.login1";
constexpr auto LogindPath = "/org/freedesktop/login1";
constexpr auto LogindManager = "org.freedesktop.login1.Manager";

constexpr auto ScreenSaverService = "org.freedesktop.ScreenSaver";
constexpr auto ScreenSaverPath = "/ScreenSaver";
constexpr auto ScreenSaverInterface = "org.freedesktop.ScreenSaver";

QString readFile(const QString &path)
{
    QFile file(path);

    if (!file.open(QIODevice::ReadOnly))
        return {};

    return QString::fromUtf8(file.readAll()).trimmed();
}
}

PowerControl::PowerControl(QObject *parent)
    : QObject(parent)
{
    updateBattery();
    refreshCapabilities();

    m_batteryTimer.setInterval(30000);

    connect(
        &m_batteryTimer,
        &QTimer::timeout,
        this,
        &PowerControl::updateBattery
    );

    m_batteryTimer.start();
}

bool PowerControl::batteryAvailable() const { return m_batteryAvailable; }
int PowerControl::batteryPercent() const { return m_batteryPercent; }
bool PowerControl::batteryCharging() const { return m_batteryCharging; }

bool PowerControl::canLock() const { return m_canLock; }
bool PowerControl::canSuspend() const { return m_canSuspend; }
bool PowerControl::canPowerOff() const { return m_canPowerOff; }
bool PowerControl::canReboot() const { return m_canReboot; }

void PowerControl::updateBattery()
{
    const QDir powerSupply(QStringLiteral("/sys/class/power_supply"));

    bool available = false;
    int percent = -1;
    bool charging = false;

    const QStringList devices =
        powerSupply.entryList(QDir::Dirs | QDir::NoDotAndDotDot);

    for (const QString &device : devices) {
        const QString base = powerSupply.filePath(device);

        const QString type = readFile(base + QStringLiteral("/type"));

        if (type.compare(QStringLiteral("Battery"), Qt::CaseInsensitive) != 0)
            continue;

        available = true;

        bool ok = false;
        const int capacity =
            readFile(base + QStringLiteral("/capacity")).toInt(&ok);

        if (ok)
            percent = capacity;

        const QString status = readFile(base + QStringLiteral("/status"));

        charging =
            status.compare(QStringLiteral("Charging"), Qt::CaseInsensitive) == 0
            || status.compare(QStringLiteral("Full"), Qt::CaseInsensitive) == 0;

        break;
    }

    if (
        m_batteryAvailable == available
        && m_batteryPercent == percent
        && m_batteryCharging == charging
    ) {
        return;
    }

    m_batteryAvailable = available;
    m_batteryPercent = percent;
    m_batteryCharging = charging;

    emit batteryChanged();
}

// Quatre questions posées en parallèle sur D-Bus ; le résultat est
// publié quand la dernière réponse arrive.
void PowerControl::refreshCapabilities()
{
    struct Answers
    {
        quint64 generation = 0;
        int pending = 4;
        bool lock = false;
        bool suspend = false;
        bool off = false;
        bool reboot = false;
    };

    auto answers = QSharedPointer<Answers>::create();
    answers->generation = ++m_capabilitiesGeneration;

    const auto ask = [this, answers](
        const QDBusConnection &bus,
        const QDBusMessage &message,
        bool Answers::*field,
        auto accept
    )
    {
        auto *watcher = new QDBusPendingCallWatcher(
            bus.asyncCall(message),
            this
        );

        connect(
            watcher,
            &QDBusPendingCallWatcher::finished,
            this,
            [this, answers, watcher, field, accept]()
            {
                watcher->deleteLater();

                if (answers->generation != m_capabilitiesGeneration)
                    return;

                const QDBusMessage reply = watcher->reply();

                (*answers).*field =
                    reply.type() == QDBusMessage::ReplyMessage
                    && accept(reply.arguments().value(0));

                if (--answers->pending > 0)
                    return;

                if (
                    m_canLock == answers->lock
                    && m_canSuspend == answers->suspend
                    && m_canPowerOff == answers->off
                    && m_canReboot == answers->reboot
                ) {
                    return;
                }

                m_canLock = answers->lock;
                m_canSuspend = answers->suspend;
                m_canPowerOff = answers->off;
                m_canReboot = answers->reboot;

                emit capabilitiesChanged();
            }
        );
    };

    // Un service de verrouillage est-il présent sur le bus de session ?
    QDBusMessage hasLock = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.DBus"),
        QStringLiteral("/org/freedesktop/DBus"),
        QStringLiteral("org.freedesktop.DBus"),
        QStringLiteral("NameHasOwner")
    );

    hasLock << QString::fromLatin1(ScreenSaverService);

    ask(
        QDBusConnection::sessionBus(),
        hasLock,
        &Answers::lock,
        [](const QVariant &value) { return value.toBool(); }
    );

    // logind répond "yes" ou "challenge" quand l'action est permise.
    const auto logindAllows = [](const QVariant &value)
    {
        const QString answer = value.toString();

        return answer == QLatin1String("yes")
            || answer == QLatin1String("challenge");
    };

    const auto logindQuestion = [](const QString &method)
    {
        return QDBusMessage::createMethodCall(
            QString::fromLatin1(LogindService),
            QString::fromLatin1(LogindPath),
            QString::fromLatin1(LogindManager),
            method
        );
    };

    const QDBusConnection system = QDBusConnection::systemBus();

    ask(system, logindQuestion(QStringLiteral("CanSuspend")),
        &Answers::suspend, logindAllows);
    ask(system, logindQuestion(QStringLiteral("CanPowerOff")),
        &Answers::off, logindAllows);
    ask(system, logindQuestion(QStringLiteral("CanReboot")),
        &Answers::reboot, logindAllows);
}

void PowerControl::logindCall(const QString &method)
{
    QDBusMessage message = QDBusMessage::createMethodCall(
        QString::fromLatin1(LogindService),
        QString::fromLatin1(LogindPath),
        QString::fromLatin1(LogindManager),
        method
    );

    // true = autoriser l'interaction (polkit) si nécessaire
    message << true;

    QDBusConnection::systemBus().asyncCall(message);
}

void PowerControl::lock()
{
    if (!m_canLock) {
        qWarning() << "Nashi PowerControl: aucun service de verrouillage";
        return;
    }

    QDBusMessage message = QDBusMessage::createMethodCall(
        QString::fromLatin1(ScreenSaverService),
        QString::fromLatin1(ScreenSaverPath),
        QString::fromLatin1(ScreenSaverInterface),
        QStringLiteral("Lock")
    );

    QDBusConnection::sessionBus().asyncCall(message);
}

void PowerControl::suspend()
{
    if (m_canSuspend)
        logindCall(QStringLiteral("Suspend"));
}

void PowerControl::powerOff()
{
    if (m_canPowerOff)
        logindCall(QStringLiteral("PowerOff"));
}

void PowerControl::reboot()
{
    if (m_canReboot)
        logindCall(QStringLiteral("Reboot"));
}
