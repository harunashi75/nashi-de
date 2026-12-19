#include "powerfallback.h"

#include <KIdleTime>
#include <KScreenDpms/Dpms>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

namespace
{
const auto Config = QStringLiteral("powerdevilrc");
const auto PowerSupply = QStringLiteral("/sys/class/power_supply");

QString configPath()
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)).filePath(Config);
}

QDBusMessage logind(const QString &method)
{
    return QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.login1"),
        QStringLiteral("/org/freedesktop/login1"), QStringLiteral("org.freedesktop.login1.Manager"), method);
}
}

PowerFallback::PowerFallback(QObject *parent)
    : QObject(parent)
    , m_dpms(new KScreen::Dpms(this))
{
    connect(KIdleTime::instance(), qOverload<int, int>(&KIdleTime::timeoutReached), this,
        [this](int id, int) { onIdle(id); });

    // Le fichier est remplacé à chaque enregistrement : le surveiller à nouveau
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this] { reload(); watchConfig(); });
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] {
        if (QFileInfo::exists(configPath())) {
            reload();
            watchConfig();
        }
    });
    watchConfig();

    // Secteur ou batterie : /sys ne prévient pas, on regarde toutes les 30 s
    m_sourceTimer.setInterval(30000);
    connect(&m_sourceTimer, &QTimer::timeout, this, [this] {
        const QString source = PowerPolicy::source(PowerSupply, PowerPolicy::lowBatteryPercent(Config));
        if (source != m_source)
            reload();
    });
    m_sourceTimer.start();

    reload();
}

PowerFallback::~PowerFallback()
{
    clearTimeouts();
}

void PowerFallback::watchConfig()
{
    if (!m_watcher.files().isEmpty())
        m_watcher.removePaths(m_watcher.files());
    if (!m_watcher.directories().isEmpty())
        m_watcher.removePaths(m_watcher.directories());
    const QString path = configPath();
    if (QFileInfo::exists(path))
        m_watcher.addPath(path);
    else
        m_watcher.addPath(QFileInfo(path).absolutePath());
}

void PowerFallback::clearTimeouts()
{
    for (int *id : {&m_displayTimeout, &m_actionTimeout}) {
        if (*id >= 0)
            KIdleTime::instance()->removeIdleTimeout(*id);
        *id = -1;
    }
}

void PowerFallback::reload()
{
    const QString source = PowerPolicy::source(PowerSupply, PowerPolicy::lowBatteryPercent(Config));
    const bool sourceChanged = source != m_source;
    m_source = source;
    m_policy = PowerPolicy::policy(Config, source);

    clearTimeouts();
    if (m_policy.displayOffSeconds > 0)
        m_displayTimeout = KIdleTime::instance()->addIdleTimeout(m_policy.displayOffSeconds * 1000);
    if (m_policy.idleAction != PowerPolicy::None && m_policy.idleActionSeconds > 0)
        m_actionTimeout = KIdleTime::instance()->addIdleTimeout(m_policy.idleActionSeconds * 1000);

    // Comme PowerDevil : le mode du profil, quand on passe à ce profil
    if (sourceChanged && !m_policy.performance.isEmpty())
        applyPerformance(m_policy.performance);
}

void PowerFallback::onIdle(int id)
{
    if (id != m_displayTimeout && id != m_actionTimeout)
        return;
    const int action = id == m_displayTimeout ? int(PowerPolicy::DisplayOff) : m_policy.idleAction;

    // Une vidéo, une présentation, un appel : un programme a demandé à
    // logind de ne pas passer en inactivité
    auto message = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.login1"),
        QStringLiteral("/org/freedesktop/login1"), QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("Get"));
    message << QStringLiteral("org.freedesktop.login1.Manager") << QStringLiteral("BlockInhibited");
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(message, 2000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, action] {
        watcher->deleteLater();
        const QDBusPendingReply<QDBusVariant> reply = *watcher;
        const QStringList blocked = reply.isValid()
            ? reply.value().variant().toString().split(QLatin1Char(':')) : QStringList{};
        if (blocked.contains(QLatin1String("idle")))
            return;
        act(action);
    });
}

void PowerFallback::act(int action)
{
    QString method;
    switch (action) {
    case PowerPolicy::DisplayOff:
        if (m_dpms->isSupported())
            m_dpms->switchMode(KScreen::Dpms::Off);
        return;
    case PowerPolicy::Sleep: method = QStringLiteral("Suspend"); break;
    case PowerPolicy::Hibernate: method = QStringLiteral("Hibernate"); break;
    case PowerPolicy::Shutdown: method = QStringLiteral("PowerOff"); break;
    default: return;
    }

    auto message = logind(method);
    message << false;  // pas de question : personne n'est là pour répondre
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [watcher, method] {
        watcher->deleteLater();
        if (watcher->isError())
            qWarning() << "Nashi PowerFallback:" << method << "refusé :" << watcher->error().message();
    });
}

void PowerFallback::applyPerformance(const QString &profile)
{
    auto message = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.UPower.PowerProfiles"),
        QStringLiteral("/org/freedesktop/UPower/PowerProfiles"), QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("Set"));
    message << QStringLiteral("org.freedesktop.UPower.PowerProfiles") << QStringLiteral("ActiveProfile")
            << QVariant::fromValue(QDBusVariant(profile));
    QDBusConnection::systemBus().asyncCall(message);
}
