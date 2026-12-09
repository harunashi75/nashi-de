#include "powercontrol.h"

#include "controls/controllogic.h"
#include "sessionprotocol.h"

#include <QCoreApplication>
#include <cmath>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusServiceWatcher>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QSharedPointer>

namespace
{
constexpr auto LogindService = "org.freedesktop.login1";
constexpr auto LogindPath = "/org/freedesktop/login1";
constexpr auto LogindManager = "org.freedesktop.login1.Manager";
constexpr auto LogindSessionPath = "/org/freedesktop/login1/session/self";
constexpr auto LogindSession = "org.freedesktop.login1.Session";

constexpr auto ScreenSaverService = "org.freedesktop.ScreenSaver";
constexpr auto ScreenSaverPath = "/ScreenSaver";
constexpr auto ScreenSaverInterface = "org.freedesktop.ScreenSaver";
constexpr auto PowerManagementService = "org.kde.Solid.PowerManagement";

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
    auto *services = new QDBusServiceWatcher(
        QString::fromLatin1(ScreenSaverService),
        QDBusConnection::sessionBus(),
        QDBusServiceWatcher::WatchForOwnerChange,
        this
    );
    services->addWatchedService(QString::fromLatin1(PowerManagementService));
    connect(services, &QDBusServiceWatcher::serviceOwnerChanged,
            this, &PowerControl::refreshCapabilities);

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

void PowerControl::lockOnLidClose()
{
    QDBusConnection::systemBus().connect(
        QString::fromLatin1(LogindService),
        QString::fromLatin1(LogindPath),
        QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("PropertiesChanged"),
        this,
        SLOT(onLogindPropertiesChanged(QString,QVariantMap))
    );
}

void PowerControl::onLogindPropertiesChanged(const QString &interface, const QVariantMap &properties)
{
    if (interface != QLatin1String(LogindManager)
        || !properties.value(QStringLiteral("LidClosed")).toBool()) {
        return;
    }

    // Cible la session de ce shell, même si un autre bureau utilise le bus utilisateur.
    const auto message = QDBusMessage::createMethodCall(
        QString::fromLatin1(LogindService),
        QString::fromLatin1(LogindSessionPath),
        QString::fromLatin1(LogindSession),
        QStringLiteral("Lock")
    );
    QDBusConnection::systemBus().asyncCall(message);
}

bool PowerControl::batteryAvailable() const { return m_batteryAvailable; }
int PowerControl::batteryPercent() const { return m_batteryPercent; }
bool PowerControl::batteryCharging() const { return m_batteryCharging; }

bool PowerControl::canLock() const { return m_canLock; }
bool PowerControl::canSuspend() const { return m_canSuspend; }
bool PowerControl::canHibernate() const { return m_canHibernate; }
bool PowerControl::canPowerOff() const { return m_canPowerOff; }
bool PowerControl::canReboot() const { return m_canReboot; }
bool PowerControl::powerManagementAvailable() const { return m_powerManagementAvailable; }
bool PowerControl::sessionEnding() const { return m_sessionEnding; }
void PowerControl::setManagedSession(bool managed) { m_managedSession = managed; }

int PowerControl::minutesRemaining(double now, double full, double rate, bool charging)
{
    rate = std::abs(rate);
    if (rate <= 0 || now < 0 || full <= 0)
        return -1;
    const double hours = charging ? qMax(0.0, full - now) / rate : now / rate;
    // Au-delà d'une journée, le rythme du moment ne dit plus rien
    return hours > 24 ? -1 : int(std::lround(hours * 60));
}

void PowerControl::updateBattery()
{
    const QDir powerSupply(QStringLiteral("/sys/class/power_supply"));

    bool available = false;
    int percent = -1;
    bool charging = false;
    int minutes = -1;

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

        // Énergie et puissance, ou charge et courant : le quotient est le même
        const bool full = status.compare(QStringLiteral("Full"), Qt::CaseInsensitive) == 0;
        for (const auto &names : { std::pair{ "energy", "power" }, std::pair{ "charge", "current" } }) {
            bool nowOk = false, fullOk = false, rateOk = false;
            const double now = readFile(base + QStringLiteral("/%1_now").arg(QLatin1String(names.first))).toDouble(&nowOk);
            const double top = readFile(base + QStringLiteral("/%1_full").arg(QLatin1String(names.first))).toDouble(&fullOk);
            const double rate = readFile(base + QStringLiteral("/%1_now").arg(QLatin1String(names.second))).toDouble(&rateOk);
            if (nowOk && fullOk && rateOk) {
                if (!full)
                    minutes = minutesRemaining(now, top, rate, charging);
                break;
            }
        }

        break;
    }

    if (
        m_batteryAvailable == available
        && m_batteryPercent == percent
        && m_batteryCharging == charging
        && m_batteryMinutes == minutes
    ) {
        return;
    }

    m_batteryAvailable = available;
    m_batteryPercent = percent;
    m_batteryCharging = charging;
    m_batteryMinutes = minutes;

    emit batteryChanged();
}

// Interroge D-Bus en parallèle et publie le résultat complet.
void PowerControl::refreshCapabilities()
{
    struct Answers
    {
        quint64 generation = 0;
        int pending = 6;
        bool lock = false;
        bool powerManagement = false;
        bool suspend = false;
        bool hibernate = false;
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
                    && m_powerManagementAvailable == answers->powerManagement
                    && m_canSuspend == answers->suspend
                    && m_canHibernate == answers->hibernate
                    && m_canPowerOff == answers->off
                    && m_canReboot == answers->reboot
                ) {
                    return;
                }

                m_canLock = answers->lock;
                m_powerManagementAvailable = answers->powerManagement;
                m_canSuspend = answers->suspend;
                m_canHibernate = answers->hibernate;
                m_canPowerOff = answers->off;
                m_canReboot = answers->reboot;

                emit capabilitiesChanged();
            }
        );
    };

    const auto askService = [&ask](const char *service, bool Answers::*field)
    {
        QDBusMessage message = QDBusMessage::createMethodCall(
            QStringLiteral("org.freedesktop.DBus"),
            QStringLiteral("/org/freedesktop/DBus"),
            QStringLiteral("org.freedesktop.DBus"),
            QStringLiteral("NameHasOwner")
        );
        message << QString::fromLatin1(service);
        ask(QDBusConnection::sessionBus(), message, field,
            [](const QVariant &value) { return value.toBool(); });
    };

    askService(ScreenSaverService, &Answers::lock);
    askService(PowerManagementService, &Answers::powerManagement);

    const auto logindAllows = [](const QVariant &value)
    {
        return LogindLogic::allows(value.toString());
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
    ask(system, logindQuestion(QStringLiteral("CanHibernate")),
        &Answers::hibernate, logindAllows);
    ask(system, logindQuestion(QStringLiteral("CanPowerOff")),
        &Answers::off, logindAllows);
    ask(system, logindQuestion(QStringLiteral("CanReboot")),
        &Answers::reboot, logindAllows);
}

void PowerControl::reportActionFailure(const QString &message)
{
    qWarning().noquote() << "Nashi PowerControl:" << message;
    emit actionFailed(message);
}

void PowerControl::setSessionEnding(bool ending)
{
    if (m_sessionEnding == ending)
        return;
    m_sessionEnding = ending;
    emit sessionEndingChanged();
}

void PowerControl::logindCall(const QString &method, bool ending)
{
    QDBusMessage message = QDBusMessage::createMethodCall(
        QString::fromLatin1(LogindService),
        QString::fromLatin1(LogindPath),
        QString::fromLatin1(LogindManager),
        method
    );

    // true = autoriser l'interaction (polkit) si nécessaire
    message << true;

    auto *call = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(message, 120000), this);
    connect(call, &QDBusPendingCallWatcher::finished, this, [this, call, ending] {
        call->deleteLater();
        if (ending)
            setSessionEnding(false);
        if (call->isError())
            reportActionFailure(call->error().message());
    });
}

void PowerControl::endSession(const QString &method)
{
    if (m_sessionEnding)
        return;
    if (!m_managedSession) {
        if (method.isEmpty())
            QCoreApplication::quit();
        else
            logindCall(method);
        return;
    }

    setSessionEnding(true);
    // KWin demande aux clients Wayland de fermer leurs fenêtres. Une
    // réponse reçue trop tard ne déclenche pas l’arrêt de la session.
    const auto message = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.KWin"), QStringLiteral("/Session"),
        QStringLiteral("org.kde.KWin.Session"), QStringLiteral("closeWaylandWindows"));
    auto *call = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message, 45000), this);
    connect(call, &QDBusPendingCallWatcher::finished, this, [this, call, method] {
        call->deleteLater();
        const auto reply = call->reply();
        if (call->isError() || !reply.arguments().value(0).toBool()) {
            setSessionEnding(false);
            reportActionFailure(tr("La session reste ouverte. La fermeture des applications a été annulée ou n’a pas abouti."));
            return;
        }
        if (method.isEmpty())
            QCoreApplication::exit(NashiSession::LogoutExitCode);
        else
            logindCall(method, true);
    });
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

    auto *call = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message), this);
    connect(call, &QDBusPendingCallWatcher::finished, this, [this, call] {
        call->deleteLater();
        if (call->isError())
            reportActionFailure(call->error().message());
    });
}

void PowerControl::suspend()
{
    if (m_canSuspend && !m_sessionEnding)
        logindCall(QStringLiteral("Suspend"));
}

void PowerControl::hibernate()
{
    if (m_canHibernate && !m_sessionEnding)
        logindCall(QStringLiteral("Hibernate"));
}

void PowerControl::logout()
{
    endSession({});
}

void PowerControl::powerOff()
{
    if (m_canPowerOff)
        endSession(QStringLiteral("PowerOff"));
}

void PowerControl::reboot()
{
    if (m_canReboot)
        endSession(QStringLiteral("Reboot"));
}
