#include "regionsettings.h"

#include "settingscommand.h"

#include "language.h"
#include "translations.h"

#include <QDateTime>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingReply>
#include <QLocale>
#include <QTimeZone>


using namespace Qt::StringLiterals;

namespace
{
const auto localeService = u"org.freedesktop.locale1"_s;
const auto clockService = u"org.freedesktop.timedate1"_s;
const auto properties = u"org.freedesktop.DBus.Properties"_s;
const QStringList formatKeys{u"LC_TIME"_s, u"LC_NUMERIC"_s, u"LC_MONETARY"_s,
                             u"LC_MEASUREMENT"_s, u"LC_PAPER"_s};

QString objectPath(const QString &service)
{
    auto path = service;
    return u'/' + path.replace(u'.', u'/');
}

QDBusPendingCall getProperties(const QString &service)
{
    auto message = QDBusMessage::createMethodCall(service, objectPath(service), properties, u"GetAll"_s);
    message << service;
    return QDBusConnection::systemBus().asyncCall(message, 3500);
}

QString canonicalLocale(QString name)
{
    if (name.endsWith(u".utf8", Qt::CaseInsensitive) || name.endsWith(u".utf-8", Qt::CaseInsensitive))
        name = name.section(u'.', 0, 0) + u".UTF-8"_s;
    return name;
}

QVariantMap choice(const QString &id, const QString &label)
{
    return {{u"id"_s, id}, {u"label"_s, label}};
}
}

RegionSettings::RegionSettings(QObject *parent)
    : QObject(parent)
{
    for (const auto &zone : QTimeZone::availableTimeZoneIds()) {
        if (!zone.contains('/') && zone != "UTC")
            continue;
        const auto id = QString::fromUtf8(zone);
        auto title = id;
        m_zoneIds.append(id);
        m_zones.append(choice(id, title.replace(u'_', u' ')));
    }

    SettingsCommand::run(this, u"localectl"_s, {u"list-locales"_s}, [this](SettingsCommand::Result result) {
        if (result.ok() && !result.output.trimmed().isEmpty()) {
            loadLocales(result.output);
            return;
        }
        SettingsCommand::run(this, u"locale"_s, {u"-a"_s}, [this](SettingsCommand::Result fallback) {
            loadLocales(fallback.output);
        });
    });

    // Changée ici ou ailleurs : le libellé « Comme le système » se retraduit aussi
    connect(Nashi::LanguageNotifier::instance(), &Nashi::LanguageNotifier::changed,
            this, &RegionSettings::nashiLanguageChanged);

    auto bus = QDBusConnection::systemBus();
    bus.connect(localeService, objectPath(localeService), properties, u"PropertiesChanged"_s, this, SLOT(refreshLocale()));
    bus.connect(clockService, objectPath(clockService), properties, u"PropertiesChanged"_s, this, SLOT(refreshClock()));
    refreshLocale();
    refreshClock();
}

void RegionSettings::loadLocales(const QByteArray &data)
{
    for (const auto &line : data.split('\n')) {
        const auto id = canonicalLocale(QString::fromUtf8(line).trimmed());
        if (!id.isEmpty() && id != u"POSIX" && !m_localeIds.contains(id))
            m_localeIds.append(id);
    }
    m_localeIds.sort();
    for (const auto &id : m_localeIds) {
        const QLocale locale(id.section(u'.', 0, 0));
        const auto native = locale.nativeLanguageName();
        m_locales.append(choice(id, native.isEmpty() ? id : u"%1 · %2"_s.arg(native, id)));
    }
    emit localeChanged();
}

QString RegionSettings::language() const
{
    return canonicalLocale(m_locale.value(u"LANG"_s, u"C"_s).toString());
}

QString RegionSettings::region() const
{
    const auto first = canonicalLocale(m_locale.value(formatKeys.first()).toString());
    for (const auto &key : formatKeys) {
        if (canonicalLocale(m_locale.value(key).toString()) != first)
            return u"mixed"_s;
    }
    return first;
}

QString RegionSettings::timezone() const { return m_clock.value(u"Timezone"_s).toString(); }
bool RegionSettings::canNtp() const { return m_clock.value(u"CanNTP"_s).toBool(); }
bool RegionSettings::ntp() const { return m_clock.value(u"NTP"_s).toBool(); }
bool RegionSettings::synchronized() const { return m_clock.value(u"NTPSynchronized"_s).toBool(); }

void RegionSettings::refreshLocale()
{
    const auto generation = ++m_localeRead;
    auto *call = new QDBusPendingCallWatcher(getProperties(localeService), this);
    connect(call, &QDBusPendingCallWatcher::finished, this, [this, generation](QDBusPendingCallWatcher *watcher) {
        const QDBusPendingReply<QVariantMap> reply = *watcher;
        watcher->deleteLater();
        if (generation != m_localeRead)
            return;
        m_localeAvailable = reply.isValid();
        m_locale.clear();
        if (m_localeAvailable) {
            const auto entries = qdbus_cast<QStringList>(reply.value().value(u"Locale"_s));
            for (const auto &entry : entries) {
                const qsizetype separator = entry.indexOf(u'=');
                if (separator > 0)
                    m_locale.insert(entry.left(separator), entry.mid(separator + 1));
            }
        }
        emit localeChanged();
        finishWrite(localeService);
    });
}

void RegionSettings::refreshClock()
{
    const auto generation = ++m_clockRead;
    auto *call = new QDBusPendingCallWatcher(getProperties(clockService), this);
    connect(call, &QDBusPendingCallWatcher::finished, this, [this, generation](QDBusPendingCallWatcher *watcher) {
        const QDBusPendingReply<QVariantMap> reply = *watcher;
        watcher->deleteLater();
        if (generation != m_clockRead)
            return;
        m_clockAvailable = reply.isValid();
        m_clock = m_clockAvailable ? reply.value() : QVariantMap{};
        emit clockChanged();
        finishWrite(clockService);
    });
}

void RegionSettings::setLanguage(const QString &value)
{
    if (!m_localeAvailable || !m_localeIds.contains(value))
        return;
    auto locale = m_locale;
    locale.insert(u"LANG"_s, value);
    locale.remove(u"LANGUAGE"_s);
    writeLocale(locale);
}

QString RegionSettings::nashiLanguage() const
{
    return Nashi::interfaceLanguage();
}

QVariantList RegionSettings::nashiLanguages() const
{
    QVariantList result { choice(QString(), tr("Comme le système")) };
    for (const QString &code : Nashi::interfaceLanguages()) {
        // Chaque langue dans sa propre langue : on la retrouve même sans la lire
        QString name = QLocale(code).nativeLanguageName();
        if (!name.isEmpty())
            name[0] = name[0].toUpper();
        result.append(choice(code, name.isEmpty() ? code : name));
    }
    return result;
}

void RegionSettings::setNashiLanguage(const QString &code)
{
    if (code == Nashi::interfaceLanguage())
        return;
    if (!Nashi::setLanguage(code))
        emit failed(tr("Impossible de changer la langue de Nashi."));
    emit nashiLanguageChanged();
}

void RegionSettings::setRegion(const QString &value)
{
    if (!m_localeAvailable || (!value.isEmpty() && !m_localeIds.contains(value)))
        return;
    auto locale = m_locale;
    for (const auto &key : formatKeys) {
        if (value.isEmpty())
            locale.remove(key);
        else
            locale.insert(key, value);
    }
    writeLocale(locale);
}

void RegionSettings::writeLocale(QVariantMap entries)
{
    QStringList values;
    for (auto it = entries.cbegin(); it != entries.cend(); ++it)
        values.append(it.key() + u'=' + it.value().toString());
    write(localeService, u"SetLocale"_s, {values, true});
}

void RegionSettings::setTimezone(const QString &value)
{
    if (m_clockAvailable && m_zoneIds.contains(value))
        write(clockService, u"SetTimezone"_s, {value, true});
}

void RegionSettings::setNtp(bool enabled)
{
    if (m_clockAvailable && canNtp())
        write(clockService, u"SetNTP"_s, {enabled, true});
}

void RegionSettings::setClock(const QString &date, const QString &time)
{
    if (!m_clockAvailable || ntp())
        return;
    const QTimeZone zone(timezone().toUtf8());
    const auto enteredDate = QDate::fromString(date, Qt::ISODate);
    const auto enteredTime = QTime::fromString(time, u"HH:mm:ss"_s);
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
    const QDateTime value(enteredDate, enteredTime, zone, QDateTime::TransitionResolution::Reject);
#else
    const QDateTime value(enteredDate, enteredTime, zone);
#endif
    if (!value.isValid() || value.date() != enteredDate || value.time() != enteredTime) {
        emit failed(tr("Saisissez une date et une heure valides pour ce fuseau horaire."));
        return;
    }
    write(clockService, u"SetTime"_s, {value.toMSecsSinceEpoch() * 1000, false, true});
}

QVariantMap RegionSettings::clockText() const
{
    const QTimeZone zone(timezone().toUtf8());
    const auto now = zone.isValid() ? QDateTime::currentDateTime(zone) : QDateTime::currentDateTime();
    return {{u"date"_s, now.date().toString(Qt::ISODate)}, {u"time"_s, now.time().toString(u"HH:mm:ss"_s)}};
}

void RegionSettings::write(const QString &service, const QString &method, const QVariantList &args)
{
    if (m_busy)
        return;
    auto message = QDBusMessage::createMethodCall(service, objectPath(service), service, method);
    message.setArguments(args);
    message.setInteractiveAuthorizationAllowed(true);
    m_busy = true;
    emit busyChanged();
    auto *call = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(message, 120000), this);
    connect(call, &QDBusPendingCallWatcher::finished, this, [this, service, method](QDBusPendingCallWatcher *watcher) {
        const QDBusPendingReply<> reply = *watcher;
        watcher->deleteLater();
        m_waitingFor = service;
        m_pendingClockSet = method == u"SetTime" && !reply.isError();
        if (reply.isError()) {
            qWarning() << reply.error();
            emit failed(tr("Impossible d’appliquer le réglage système."));
        }
        if (service == localeService)
            refreshLocale();
        else
            refreshClock();
    });
}

void RegionSettings::finishWrite(const QString &service)
{
    if (m_waitingFor != service)
        return;
    m_waitingFor.clear();
    m_busy = false;
    emit busyChanged();
    if (m_pendingClockSet) {
        m_pendingClockSet = false;
        emit clockSet();
    }
}
