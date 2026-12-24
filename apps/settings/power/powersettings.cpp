#include "powersettings.h"

#include "controls/powerpolicy.h"

#include <KConfigGroup>
#include <KSharedConfig>

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QGuiApplication>

using namespace Qt::StringLiterals;

namespace
{
const auto service = u"org.kde.Solid.PowerManagement"_s;
const auto path = u"/org/kde/Solid/PowerManagement"_s;
const auto performanceInterface = service + u".Actions.PowerProfile"_s;
const auto performancePath = path + u"/Actions/PowerProfile"_s;
const QStringList powerSources{u"AC"_s, u"Battery"_s, u"LowBattery"_s};

// power-profiles-daemon, quand PowerDevil n'est pas là pour le relayer
const auto profilesService = u"org.freedesktop.UPower.PowerProfiles"_s;
const auto profilesPath = u"/org/freedesktop/UPower/PowerProfiles"_s;
const auto propertiesInterface = u"org.freedesktop.DBus.Properties"_s;

const auto displayGroup = u"Display"_s;
const auto suspendGroup = u"SuspendAndShutdown"_s;
const auto performanceGroup = u"Performance"_s;
const auto dimEnabled = u"DimDisplayWhenIdle"_s;
const auto dimDelay = u"DimDisplayIdleTimeoutSec"_s;
const auto displayEnabled = u"TurnOffDisplayWhenIdle"_s;
const auto displayDelay = u"TurnOffDisplayIdleTimeoutSec"_s;
const auto sleepDelay = u"AutoSuspendIdleTimeoutSec"_s;
const auto sleepAction = u"AutoSuspendAction"_s;
const auto lidAction = u"LidAction"_s;
const auto inhibitLid = u"InhibitLidActionWhenExternalMonitorPresent"_s;
const auto performanceProfile = u"PowerProfile"_s;

// Valeurs de PowerDevil::PowerButtonAction dans powerdevilrc.
enum Action { None = 0, Sleep = 1, Hibernate = 2, Shutdown = 8, Lock = 32, DisplayOff = 64 };
constexpr int DefaultSetting = -1;
constexpr int MaximumDelay = 24 * 60 * 60;

KSharedConfig::Ptr config()
{
    return KSharedConfig::openConfig(u"powerdevilrc"_s, KConfig::NoGlobals);
}

QDBusPendingCall callPower(const QString &method, const QVariantList &args = {}, bool performance = false)
{
    auto message = QDBusMessage::createMethodCall(service, performance ? performancePath : path,
        performance ? performanceInterface : service, method);
    message.setArguments(args);
    return QDBusConnection::sessionBus().asyncCall(message, 3000);
}

int displayTimeout(const KConfigGroup &group, const QString &enabled, const QString &delay)
{
    if (!group.readEntry(enabled, true))
        return 0;
    return group.readEntry(delay, DefaultSetting);
}
}

PowerSettings::PowerSettings(QObject *parent)
    : QObject(parent)
    , m_managedByNashi(!PowerPolicy::powerDevilInstalled())
{
    if (m_managedByNashi) {
        QDBusConnection::systemBus().connect(profilesService, profilesPath, propertiesInterface,
            u"PropertiesChanged"_s, this, SLOT(refreshPerformance()));
    }
    auto bus = QDBusConnection::sessionBus();
    auto *watcher = new QDBusServiceWatcher(service, bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &PowerSettings::refreshService);
    bus.connect(service, path, service, u"profileChanged"_s, this, SLOT(setReportedProfile(QString)));
    bus.connect(service, path, service, u"configurationReloaded"_s, this, SLOT(refreshPolicy()));
    bus.connect(service, path, service, u"supportedActionsChanged"_s, this, SLOT(refreshPerformance()));
    bus.connect(service, performancePath, performanceInterface, u"currentProfileChanged"_s,
                this, SLOT(refreshPerformance()));
    bus.connect(service, performancePath, performanceInterface, u"profileChoicesChanged"_s,
                this, SLOT(refreshPerformance()));
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive)
            refreshService();
    });

    const auto hibernate = QDBusMessage::createMethodCall(u"org.freedesktop.login1"_s,
        u"/org/freedesktop/login1"_s, u"org.freedesktop.login1.Manager"_s, u"CanHibernate"_s);
    auto *capability = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(hibernate, 2000), this);
    connect(capability, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *call) {
        const QDBusPendingReply<QString> reply = *call;
        call->deleteLater();
        m_canHibernate = reply.isValid() && (reply.value() == u"yes" || reply.value() == u"challenge");
        emit serviceChanged();
    });

    refreshPolicy();
    refreshService();
}

void PowerSettings::refreshService()
{
    if (m_managedByNashi) {
        // Le capot reste à logind : pas de réglage ici
        m_available = true;
        m_lidPresent = false;
        const auto config = u"powerdevilrc"_s;
        setReportedProfile(PowerPolicy::source(u"/sys/class/power_supply"_s, PowerPolicy::lowBatteryPercent(config)));
        refreshPolicy();
        refreshPerformance();
        return;
    }

    const auto generation = ++m_serviceGeneration;
    auto *profile = new QDBusPendingCallWatcher(callPower(u"currentProfile"_s), this);
    connect(profile, &QDBusPendingCallWatcher::finished, this, [this, generation](QDBusPendingCallWatcher *call) {
        const QDBusPendingReply<QString> reply = *call;
        call->deleteLater();
        if (generation != m_serviceGeneration)
            return;
        m_available = reply.isValid();
        setReportedProfile(reply.isValid() ? reply.value() : QString{});
    });

    auto *lid = new QDBusPendingCallWatcher(callPower(u"isLidPresent"_s), this);
    connect(lid, &QDBusPendingCallWatcher::finished, this, [this, generation](QDBusPendingCallWatcher *call) {
        const QDBusPendingReply<bool> reply = *call;
        call->deleteLater();
        if (generation != m_serviceGeneration)
            return;
        m_lidPresent = reply.isValid() && reply.value();
        emit serviceChanged();
    });

    refreshPolicy();
    refreshPerformance();
}

void PowerSettings::setReportedProfile(const QString &profile)
{
    m_activeProfile = profile;
    if (!m_profileSelected && powerSources.contains(profile) && profile != m_editedProfile) {
        m_editedProfile = profile;
        refreshPolicy();
    }
    emit serviceChanged();
}

void PowerSettings::refreshProfilesDaemon()
{
    const auto generation = ++m_performanceGeneration;
    auto message = QDBusMessage::createMethodCall(profilesService, profilesPath, propertiesInterface, u"GetAll"_s);
    message << profilesService;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(message, 2000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, generation](QDBusPendingCallWatcher *call) {
        const QDBusPendingReply<QVariantMap> reply = *call;
        call->deleteLater();
        if (generation != m_performanceGeneration)
            return;
        QStringList choices;
        if (reply.isValid()) {
            // Profiles : aa{sv}, chaque entrée a sa clé « Profile »
            const auto profiles = reply.value().value(u"Profiles"_s).value<QDBusArgument>();
            profiles.beginArray();
            while (!profiles.atEnd()) {
                QVariantMap entry;
                profiles >> entry;
                const auto name = entry.value(u"Profile"_s).toString();
                if (!name.isEmpty())
                    choices.append(name);
            }
            profiles.endArray();
        }
        m_performanceChoices = choices;
        m_activePerformance = reply.isValid() ? reply.value().value(u"ActiveProfile"_s).toString() : QString{};
        emit performanceChanged();
    });
}

void PowerSettings::refreshPerformance()
{
    if (m_managedByNashi) {
        refreshProfilesDaemon();
        return;
    }

    const auto generation = ++m_performanceGeneration;
    auto *choices = new QDBusPendingCallWatcher(callPower(u"profileChoices"_s, {}, true), this);
    connect(choices, &QDBusPendingCallWatcher::finished, this, [this, generation](QDBusPendingCallWatcher *call) {
        const QDBusPendingReply<QStringList> reply = *call;
        call->deleteLater();
        if (generation != m_performanceGeneration)
            return;
        m_performanceChoices = reply.isValid() ? reply.value() : QStringList{};
        emit performanceChanged();
    });

    auto *current = new QDBusPendingCallWatcher(callPower(u"currentProfile"_s, {}, true), this);
    connect(current, &QDBusPendingCallWatcher::finished, this, [this, generation](QDBusPendingCallWatcher *call) {
        const QDBusPendingReply<QString> reply = *call;
        call->deleteLater();
        if (generation != m_performanceGeneration)
            return;
        m_activePerformance = reply.isValid() ? reply.value() : QString{};
        emit performanceChanged();
    });
}

void PowerSettings::refreshPolicy()
{
    auto settings = config();
    settings->reparseConfiguration();
    const auto profile = settings->group(m_editedProfile);
    const auto display = profile.group(displayGroup);
    const auto suspend = profile.group(suspendGroup);
    m_policy = {
        {u"dimDelay"_s, displayTimeout(display, dimEnabled, dimDelay)},
        {u"displayDelay"_s, displayTimeout(display, displayEnabled, displayDelay)},
        {u"sleepDelay"_s, suspend.readEntry(sleepDelay, DefaultSetting)},
        {u"sleepAction"_s, suspend.readEntry(sleepAction, DefaultSetting)},
        {u"lidAction"_s, suspend.readEntry(lidAction, DefaultSetting)},
        {u"inhibitLid"_s, suspend.readEntry(inhibitLid, true)},
        {u"performance"_s, profile.group(performanceGroup).readEntry(performanceProfile, QString{})},
    };
    emit policyChanged();
}

void PowerSettings::editProfile(const QString &profile)
{
    if (!powerSources.contains(profile))
        return;
    m_profileSelected = true;
    m_editedProfile = profile;
    refreshPolicy();
}

void PowerSettings::setDelay(const QString &setting, int seconds)
{
    if (seconds < DefaultSetting || seconds > MaximumDelay)
        return;

    const auto delayValue = seconds == DefaultSetting ? QVariant{} : QVariant(seconds);
    if (setting == u"sleep" && seconds != 0) {
        save(suspendGroup, {{sleepDelay, delayValue}});
        return;
    }
    if (setting != u"dim" && setting != u"display")
        return;

    const bool dim = setting == u"dim";
    const auto enabledKey = dim ? dimEnabled : displayEnabled;
    const auto delayKey = dim ? dimDelay : displayDelay;
    QVariantMap entries;
    entries.insert(enabledKey, seconds == DefaultSetting ? QVariant{} : QVariant(seconds > 0));
    if (seconds != 0)
        entries.insert(delayKey, delayValue);
    save(displayGroup, entries);
}

void PowerSettings::setAction(const QString &setting, int action)
{
    const bool lid = setting == u"lid";
    if (lid ? !m_lidPresent : setting != u"sleep")
        return;
    if (action != DefaultSetting && action != None && action != Sleep && action != Shutdown
        && !(action == Hibernate && m_canHibernate) && !(lid && (action == Lock || action == DisplayOff)))
        return;
    save(suspendGroup, {{lid ? lidAction : sleepAction, action == DefaultSetting ? QVariant{} : QVariant(action)}});
}

void PowerSettings::setInhibitLid(bool inhibit)
{
    if (m_lidPresent)
        save(suspendGroup, {{inhibitLid, inhibit}});
}

void PowerSettings::setConfiguredPerformance(const QString &profile)
{
    if (profile.isEmpty() || m_performanceChoices.contains(profile))
        save(performanceGroup, {{performanceProfile, profile.isEmpty() ? QVariant{} : QVariant(profile)}});
}

void PowerSettings::setActivePerformance(const QString &profile)
{
    if (m_busy || !m_performanceChoices.contains(profile))
        return;

    setBusy(true);
    const auto call = [&] {
        if (!m_managedByNashi)
            return callPower(u"setProfile"_s, {profile}, true);
        auto message = QDBusMessage::createMethodCall(profilesService, profilesPath, propertiesInterface, u"Set"_s);
        message << profilesService << u"ActiveProfile"_s << QVariant::fromValue(QDBusVariant(profile));
        return QDBusConnection::systemBus().asyncCall(message, 3000);
    }();
    auto *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *done) {
        const QDBusPendingReply<> reply = *done;
        done->deleteLater();
        if (reply.isError())
            emit failed(tr("Impossible de changer le mode de puissance."));
        refreshPerformance();
        setBusy(false);
    });
}

void PowerSettings::save(const QString &section, const QVariantMap &entries)
{
    if (m_busy || !m_available)
        return;

    auto settings = config();
    settings->reparseConfiguration();
    auto group = settings->group(m_editedProfile).group(section);
    for (auto it = entries.cbegin(); it != entries.cend(); ++it) {
        if (group.isEntryImmutable(it.key())) {
            emit failed(tr("Ce réglage d’énergie est verrouillé."));
            return;
        }
    }
    for (auto it = entries.cbegin(); it != entries.cend(); ++it) {
        if (it.value().isValid())
            group.writeEntry(it.key(), it.value());
        else
            group.revertToDefault(it.key());
    }
    if (!settings->syncNow()) {
        settings->markAsClean();
        refreshPolicy();
        emit failed(tr("Impossible d’enregistrer le profil d’énergie."));
        return;
    }
    refreshPolicy();
    // Le bureau Nashi surveille le fichier : rien à prévenir
    if (m_managedByNashi)
        return;
    setBusy(true);
    auto *watcher = new QDBusPendingCallWatcher(callPower(u"refreshStatus"_s), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *call) {
        const QDBusPendingReply<> reply = *call;
        call->deleteLater();
        if (reply.isError())
            emit failed(tr("Le profil a été enregistré. PowerDevil n’a pas confirmé son rechargement."));
        setBusy(false);
    });
}

void PowerSettings::setBusy(bool busy)
{
    m_busy = busy;
    emit busyChanged();
}
