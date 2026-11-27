#include "powercontrol.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusReply>
#include <QDebug>
#include <QDir>
#include <QFile>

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

// logind répond "yes" ou "challenge" quand l'action est permise.
bool PowerControl::logindAllows(const QString &method) const
{
    QDBusInterface logind(
        QString::fromLatin1(LogindService),
        QString::fromLatin1(LogindPath),
        QString::fromLatin1(LogindManager),
        QDBusConnection::systemBus()
    );

    if (!logind.isValid())
        return false;

    const QDBusReply<QString> reply = logind.call(method);

    if (!reply.isValid())
        return false;

    return reply.value() == QStringLiteral("yes")
        || reply.value() == QStringLiteral("challenge");
}

void PowerControl::refreshCapabilities()
{
    const bool lock =
        QDBusConnection::sessionBus().interface()
        && QDBusConnection::sessionBus().interface()
               ->isServiceRegistered(QString::fromLatin1(ScreenSaverService));

    const bool suspend = logindAllows(QStringLiteral("CanSuspend"));
    const bool off = logindAllows(QStringLiteral("CanPowerOff"));
    const bool reboot = logindAllows(QStringLiteral("CanReboot"));

    if (
        m_canLock == lock
        && m_canSuspend == suspend
        && m_canPowerOff == off
        && m_canReboot == reboot
    ) {
        return;
    }

    m_canLock = lock;
    m_canSuspend = suspend;
    m_canPowerOff = off;
    m_canReboot = reboot;

    emit capabilitiesChanged();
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
