#include "appcontrolsclient.h"

#include "appcontrols.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QJsonArray>
#include <QJsonDocument>
#include <QVariantMap>

#include <algorithm>
#include <memory>

using namespace Qt::StringLiterals;

AppControlsClient::AppControlsClient(QObject *parent)
    : QObject(parent)
{
    QDBusConnection::sessionBus().connect(u"org.freedesktop.DBus"_s, u"/org/freedesktop/DBus"_s,
        u"org.freedesktop.DBus"_s, u"NameOwnerChanged"_s, this, SLOT(nameChanged(QString)));
    m_scan.setSingleShot(true);
    m_scan.setInterval(60);
    connect(&m_scan, &QTimer::timeout, this, &AppControlsClient::scan);
    // Relire chaque seconde ne dure pas : le temps qu'un contrôle est montré
    m_watching.setInterval(1000);
    connect(&m_watching, &QTimer::timeout, this, &AppControlsClient::scan);
    m_scan.start();
}

void AppControlsClient::nameChanged(const QString &name)
{
    if (name.startsWith(QLatin1String(AppControls::ServicePrefix)))
        m_scan.start();
}

QString AppControlsClient::kind(const Entry &entry, const QString &local)
{
    const QString instance = entry.service.mid(qstrlen(AppControls::ServicePrefix));
    return QLatin1String(KindPrefix) + entry.name + u'.' + instance + u'.' + local;
}

std::pair<QString, QString> AppControlsClient::split(const QString &kind)
{
    if (!kind.startsWith(QLatin1String(KindPrefix)))
        return {};
    const QStringList words = kind.mid(qstrlen(KindPrefix)).split(u'.');
    if (words.size() < 3 || words.at(1).isEmpty())
        return {};
    return { QLatin1String(AppControls::ServicePrefix) + words.at(1), words.mid(2).join(u'.') };
}

AppControlsClient::Entry AppControlsClient::entry(const QString &name) const
{
    for (const Entry &candidate : m_entries) {
        if (candidate.name == name)
            return candidate;
    }
    return {};
}

void AppControlsClient::refresh()
{
    m_watching.start();
    // Une app figée ou oubliée ne garde pas la relecture : elle s'arrête seule
    QTimer::singleShot(30000, this, [this] {
        if (!m_scan.isActive())
            m_watching.stop();
    });
    scan();
}

void AppControlsClient::scan()
{
    const quint64 generation = ++m_generation;
    const auto bus = QDBusConnection::sessionBus();
    const auto request = QDBusMessage::createMethodCall(u"org.freedesktop.DBus"_s, u"/org/freedesktop/DBus"_s,
        u"org.freedesktop.DBus"_s, u"ListNames"_s);
    auto *list = new QDBusPendingCallWatcher(bus.asyncCall(request, 1000), this);
    connect(list, &QDBusPendingCallWatcher::finished, this, [this, list, bus, generation] {
        list->deleteLater();
        if (generation != m_generation)
            return;
        QStringList names = list->reply().arguments().value(0).toStringList();
        names.removeIf([](const QString &name) { return !name.startsWith(QLatin1String(AppControls::ServicePrefix)); });
        if (names.isEmpty()) {
            setEntries({});
            return;
        }
        names.sort();
        struct Snapshot {
            qsizetype pending;
            QList<Entry> entries;
        };
        auto snapshot = std::make_shared<Snapshot>();
        snapshot->pending = names.size();
        for (const QString &service : std::as_const(names)) {
            auto message = QDBusMessage::createMethodCall(service,
                QLatin1String(AppControls::PathPrefix) + service.mid(qstrlen(AppControls::ServicePrefix)),
                u"org.freedesktop.DBus.Properties"_s, u"GetAll"_s);
            message << QLatin1String(AppControls::Interface);
            auto *query = new QDBusPendingCallWatcher(bus.asyncCall(message, 1000), this);
            connect(query, &QDBusPendingCallWatcher::finished, this, [this, query, snapshot, service, generation] {
                query->deleteLater();
                if (generation != m_generation)
                    return;
                if (!query->isError()) {
                    const auto properties = qdbus_cast<QVariantMap>(query->reply().arguments().value(0));
                    const QVariantList parts =
                        QJsonDocument::fromJson(properties.value(u"Parts"_s).toString().toUtf8()).array().toVariantList();
                    const QString name = properties.value(u"Name"_s).toString();
                    // Rien à montrer, ou sans nom : l'app n'a encore rien déclaré.
                    // Un point dans le nom casserait la demande des gestes
                    if (!name.isEmpty() && !name.contains(u'.') && !parts.isEmpty()) {
                        snapshot->entries.append({ service, name, properties.value(u"Title"_s).toString(),
                                                   properties.value(u"Active"_s).toBool(), parts });
                    }
                }
                if (--snapshot->pending == 0) {
                    QList<Entry> entries = snapshot->entries;
                    // L'app qu'on regarde d'abord, puis l'ordre des services
                    std::stable_sort(entries.begin(), entries.end(),
                                     [](const Entry &a, const Entry &b) { return a.active && !b.active; });
                    setEntries(entries);
                }
            });
        }
    });
}

void AppControlsClient::setEntries(QList<Entry> entries)
{
    if (entries == m_entries)
        return;
    m_entries = std::move(entries);
    emit changed();
}

void AppControlsClient::activate(const QString &service, const QString &kind, const QString &value)
{
    // Seulement ce qu'une app a déclaré elle-même
    const bool known = std::any_of(m_entries.cbegin(), m_entries.cend(),
                                   [&service](const Entry &entry) { return entry.service == service; });
    if (!known)
        return;
    auto message = QDBusMessage::createMethodCall(service,
        QLatin1String(AppControls::PathPrefix) + service.mid(qstrlen(AppControls::ServicePrefix)),
        QLatin1String(AppControls::Interface), u"Activate"_s);
    message << kind << value;
    QDBusConnection::sessionBus().asyncCall(message, 2000);
}
