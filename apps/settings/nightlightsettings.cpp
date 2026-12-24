#include "nightlightsettings.h"

#include <KConfigGroup>
#include <KSharedConfig>
#include <QSettings>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

namespace {

const QString Service = QStringLiteral("org.kde.KWin");
const QString Path = QStringLiteral("/org/kde/KWin/NightLight");
const QString Interface = QStringLiteral("org.kde.KWin.NightLight");
const QString Properties = QStringLiteral("org.freedesktop.DBus.Properties");

KSharedConfig::Ptr openConfig(const QString &name)
{
    KSharedConfig::Ptr config = KSharedConfig::openConfig(name, KConfig::NoGlobals);
    config->reparseConfiguration();
    return config;
}

QString formatTime(const QTime &time)
{
    return time.toString(QStringLiteral("HH:mm"));
}

} // namespace

NightLightSettings::NightLightSettings(QObject *parent)
    : QObject(parent)
{
    load();
    QDBusConnection::sessionBus().connect(Service, Path, Properties, QStringLiteral("PropertiesChanged"),
        this, SLOT(onPropertiesChanged(QString, QVariantMap, QStringList)));
    fetchState();
}

QTime NightLightSettings::parseTime(const QString &time)
{
    return QTime::fromString(time.trimmed(), QStringLiteral("H:mm"));
}

void NightLightSettings::load()
{
    const KConfigGroup kwin = openConfig(QStringLiteral("kwinrc"))->group(QStringLiteral("NightColor"));
    const KSharedConfig::Ptr nightTime = openConfig(QStringLiteral("knighttimerc"));
    m_active = kwin.readEntry("Active", false);
    if (kwin.readEntry("Mode", QStringLiteral("DarkLight")) == QLatin1String("Constant"))
        m_mode = QStringLiteral("Constant");
    else if (nightTime->group(QStringLiteral("General")).readEntry("Source", QStringLiteral("Location")) == QLatin1String("Times"))
        m_mode = QStringLiteral("Times");
    else
        m_mode = QStringLiteral("Automatic");
    m_temperature = qBound(MinimumTemperature, kwin.readEntry("NightTemperature", 4500), MaximumTemperature);
    const KConfigGroup times = nightTime->group(QStringLiteral("Times"));
    m_eveningBegin = formatTime(times.readEntry("SunsetStart", QTime(18, 0)));
    m_morningBegin = formatTime(times.readEntry("SunriseStart", QTime(6, 0)));
    emit settingsChanged();
}

void NightLightSettings::writeKWin(const char *key, const QString &value)
{
    KConfigGroup group = openConfig(QStringLiteral("kwinrc"))->group(QStringLiteral("NightColor"));
    group.writeEntry(key, value, KConfig::Notify);
    group.syncNow();
}

void NightLightSettings::writeNightTime(const QString &groupName, const char *key, const QVariant &value)
{
    KConfigGroup group = openConfig(QStringLiteral("knighttimerc"))->group(groupName);
    group.writeEntry(key, value, KConfig::Notify);
    group.syncNow();
}

void NightLightSettings::setActive(bool active)
{
    if (active == m_active)
        return;
    writeKWin("Active", active ? QStringLiteral("true") : QStringLiteral("false"));
    load();
}

void NightLightSettings::setNow(bool on)
{
    QSettings preferences(QStringLiteral("Nashi"), QStringLiteral("NashiDesktop"));
    const QString key = QStringLiteral("nightlight/modeBeforeNow");
    if (on) {
        if (m_mode != QLatin1String("Constant")) {
            preferences.setValue(key, m_mode);
            setMode(QStringLiteral("Constant"));
        }
        setActive(true);
    } else {
        setActive(false);
        const QString before = preferences.value(key).toString();
        if (!before.isEmpty()) {
            setMode(before);
            preferences.remove(key);
        }
    }
}

void NightLightSettings::setMode(const QString &mode)
{
    if (mode != QLatin1String("Automatic") && mode != QLatin1String("Times") && mode != QLatin1String("Constant"))
        return;
    if (mode == m_mode)
        return;
    writeKWin("Mode", mode == QLatin1String("Constant") ? QStringLiteral("Constant") : QStringLiteral("DarkLight"));
    if (mode != QLatin1String("Constant"))
        writeNightTime(QStringLiteral("General"), "Source",
            mode == QLatin1String("Times") ? QStringLiteral("Times") : QStringLiteral("Location"));
    load();
}

void NightLightSettings::setTemperature(int kelvin)
{
    const int value = qBound(MinimumTemperature, kelvin / 100 * 100, MaximumTemperature);
    if (value == m_temperature)
        return;
    writeKWin("NightTemperature", QString::number(value));
    load();
}

void NightLightSettings::setEveningBegin(const QString &time)
{
    const QTime value = parseTime(time);
    if (!value.isValid())
        return;
    writeNightTime(QStringLiteral("Times"), "SunsetStart", value);
    load();
}

void NightLightSettings::setMorningBegin(const QString &time)
{
    const QTime value = parseTime(time);
    if (!value.isValid())
        return;
    writeNightTime(QStringLiteral("Times"), "SunriseStart", value);
    load();
}

void NightLightSettings::preview(int kelvin)
{
    QDBusMessage message = QDBusMessage::createMethodCall(Service, Path, Interface, QStringLiteral("preview"));
    message << uint(qBound(MinimumTemperature, kelvin, MaximumTemperature));
    QDBusConnection::sessionBus().asyncCall(message);
}

void NightLightSettings::stopPreview()
{
    QDBusConnection::sessionBus().asyncCall(
        QDBusMessage::createMethodCall(Service, Path, Interface, QStringLiteral("stopPreview")));
}

void NightLightSettings::fetchState()
{
    QDBusMessage message = QDBusMessage::createMethodCall(Service, Path, Properties, QStringLiteral("GetAll"));
    message << Interface;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        const QDBusPendingReply<QVariantMap> reply = *call;
        if (reply.isError()) {
            m_available = false;
            emit stateChanged();
            return;
        }
        applyState(reply.value());
    });
}

void NightLightSettings::applyState(const QVariantMap &properties)
{
    if (properties.contains(QStringLiteral("available")))
        m_available = properties.value(QStringLiteral("available")).toBool();
    if (properties.contains(QStringLiteral("running")))
        m_running = properties.value(QStringLiteral("running")).toBool();
    if (properties.contains(QStringLiteral("currentTemperature")))
        m_currentTemperature = properties.value(QStringLiteral("currentTemperature")).toInt();
    emit stateChanged();
}

void NightLightSettings::onPropertiesChanged(const QString &interface, const QVariantMap &changed,
    const QStringList &invalidated)
{
    if (interface != Interface)
        return;
    applyState(changed);
    if (!invalidated.isEmpty())
        fetchState();
    // « enabled » suit Active : une autre app a pu le changer
    if (changed.contains(QStringLiteral("enabled")))
        load();
}
