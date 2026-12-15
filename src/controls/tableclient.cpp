#include "tableclient.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QVariantMap>
#include <QDBusArgument>

using namespace Qt::StringLiterals;

namespace {

// Sans accents ni majuscules
QString folded(const QString &text)
{
    QString result;
    for (const QChar c : text.simplified().normalized(QString::NormalizationForm_D)) {
        if (!c.isMark())
            result += c.toLower();
    }
    return result;
}

}

TableClient::State TableClient::current() const
{
    State best;
    qlonglong latest = 0;
    const auto bus = QDBusConnection::sessionBus();
    if (!bus.interface())
        return best;
    const QStringList services = bus.interface()->registeredServiceNames().value();
    for (const QString &service : services) {
        if (!service.startsWith("org.nashi.Table."_L1))
            continue;
        auto message = QDBusMessage::createMethodCall(service, u"/org/nashi/Table"_s,
            u"org.freedesktop.DBus.Properties"_s, u"GetAll"_s);
        message << u"org.nashi.Table"_s;
        // Un Lecteur figé ne doit pas figer le bureau
        const QDBusMessage reply = bus.call(message, QDBus::Block, 500);
        if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty())
            continue;
        const auto properties = qdbus_cast<QVariantMap>(reply.arguments().first());
        const QString name = properties.value(u"Name"_s).toString();
        const qlonglong stamp = properties.value(u"Stamp"_s).toLongLong();
        if (name.isEmpty() || stamp < latest)
            continue;
        latest = stamp;
        best = { service, name, properties.value(u"Columns"_s).toStringList(),
                 properties.value(u"Rows"_s).toStringList(),
                 properties.value(u"Kind"_s, u"table"_s).toString() };
    }
    return best;
}

void TableClient::ask(const QString &service, const QString &verb, const QString &value)
{
    auto message = QDBusMessage::createMethodCall(service, u"/org/nashi/Table"_s, u"org.nashi.Table"_s, u"Ask"_s);
    message << verb << value;
    QDBusConnection::sessionBus().asyncCall(message, 2000);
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
