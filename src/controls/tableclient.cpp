#include "tableclient.h"
#include "foldtext.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QVariantMap>
#include <QDBusArgument>

using namespace Qt::StringLiterals;

namespace {

// Sans accents ni majuscules
QString folded(const QString &text)
{
    return Nashi::foldText(text).simplified();
}

}

TableClient::TableClient(const QDBusConnection &bus, QObject *parent)
    : QObject(parent), m_bus(bus)
{
    m_watcher.setConnection(bus);
    m_watcher.setWatchMode(QDBusServiceWatcher::WatchForOwnerChange);
    // Un nom par Atelier : org.nashi.Table.instance<pid>
    m_watcher.addWatchedService(u"org.nashi.Table*"_s);
    connect(&m_watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
        [this](const QString &service, const QString &, const QString &owner) {
            if (owner.isEmpty())
                forget(service);
            else
                fetch(service);
        });
    m_bus.connect(QString(), u"/org/nashi/Table"_s, u"org.nashi.Table"_s, u"Changed"_s, this, SLOT(refresh()));
    // Les Ateliers déjà ouverts quand le bureau arrive
    refresh();
}

void TableClient::refresh()
{
    if (!m_bus.interface())
        return;
    auto *watcher = new QDBusPendingCallWatcher(m_bus.interface()->asyncCall(u"ListNames"_s), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        const QStringList services = watcher->reply().arguments().value(0).toStringList();
        for (const QString &service : services) {
            if (service.startsWith("org.nashi.Table."_L1))
                fetch(service);
        }
    });
}

void TableClient::fetch(const QString &service)
{
    auto message = QDBusMessage::createMethodCall(service, u"/org/nashi/Table"_s,
        u"org.freedesktop.DBus.Properties"_s, u"GetAll"_s);
    message << u"org.nashi.Table"_s;
    message.setAutoStartService(false);
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(message, 2000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, service] {
        watcher->deleteLater();
        const QDBusMessage reply = watcher->reply();
        if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty())
            return;
        const auto properties = qdbus_cast<QVariantMap>(reply.arguments().first());
        const Copy copy { { service, properties.value(u"Name"_s).toString(),
                              properties.value(u"Columns"_s).toStringList(),
                              properties.value(u"Rows"_s).toStringList(),
                              properties.value(u"Kind"_s, u"table"_s).toString() },
                          properties.value(u"Stamp"_s).toLongLong() };
        m_copies.insert(service, copy);
        emit changed();
    });
}

void TableClient::forget(const QString &service)
{
    if (m_copies.remove(service))
        emit changed();
}

TableClient::State TableClient::current() const
{
    State best;
    qlonglong latest = 0;
    for (const Copy &copy : m_copies) {
        if (copy.state.name.isEmpty() || copy.stamp < latest)
            continue;
        latest = copy.stamp;
        best = copy.state;
    }
    return best;
}

void TableClient::ask(const QString &service, const QString &verb, const QString &value)
{
    auto message = QDBusMessage::createMethodCall(service, u"/org/nashi/Table"_s, u"org.nashi.Table"_s, u"Ask"_s);
    message << verb << value;
    m_bus.asyncCall(message, 2000);
}

int TableClient::column(const QStringList &columns, const QString &word)
{
    const QString wanted = folded(word);
    if (wanted.isEmpty())
        return -1;
    for (int i = 0; i < columns.size(); ++i) {
        if (folded(columns.at(i)) == wanted)
            return i;
    }
    for (int i = 0; i < columns.size(); ++i) {
        if (folded(columns.at(i)).startsWith(wanted))
            return i;
    }
    return -1;
}

int TableClient::count(const QStringList &rows, const QString &word)
{
    QString wanted = folded(word);
    if (wanted.size() > 2 && (wanted.endsWith(u's') || wanted.endsWith(u'x')))
        wanted.chop(1);
    int found = 0;
    for (const QString &row : rows) {
        const QStringList cells = row.split(u'\t');
        for (const QString &cell : cells) {
            if (!wanted.isEmpty() && folded(cell).contains(wanted)) {
                ++found;
                break;
            }
        }
    }
    return found;
}
