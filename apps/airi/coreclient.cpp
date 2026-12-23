#include "coreclient.h"

#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QVariantList>
#include <QVariantMap>

using namespace Qt::StringLiterals;

namespace {

// Une liste ou une table reçue de D-Bus arrive en QDBusArgument
template<typename T>
T unpack(const QVariant &value)
{
    return value.canConvert<QDBusArgument>() ? qdbus_cast<T>(value.value<QDBusArgument>()) : value.value<T>();
}

}

ActionResult CoreClient::call(const Intent &intent, bool confirmed)
{
    auto message = QDBusMessage::createMethodCall(u"org.nashi.Core"_s, u"/org/nashi/Core"_s,
        u"org.nashi.Core"_s, u"Run"_s);
    message << intent.kind << intent.value << intent.corrected << confirmed;
    // Core ne répond qu'une fois la demande faite : le Store peut devoir
    // démarrer, lire son catalogue et interroger l'AUR
    const QDBusMessage reply = QDBusConnection::sessionBus().call(message, QDBus::Block, 60000);
    if (reply.type() != QDBusMessage::ReplyMessage) {
        ActionResult result { QCoreApplication::translate("CoreClient", "Le bureau Nashi ne répond pas : je ne peux pas agir pour l’instant.") };
        result.failed = true;
        return result;
    }
    const auto map = unpack<QVariantMap>(reply.arguments().value(0));
    ActionResult result { map.value(u"message"_s).toString() };
    result.opened = map.value(u"opened"_s).toBool();
    result.failed = map.value(u"failed"_s).toBool();
    result.confirm = map.value(u"confirm"_s).toBool();
    result.choiceKind = map.value(u"choiceKind"_s).toString();
    for (const QVariant &choice : unpack<QVariantList>(map.value(u"choices"_s))) {
        const auto entry = unpack<QVariantMap>(choice);
        result.choices.append({ entry.value(u"id"_s).toString(), entry.value(u"name"_s).toString() });
    }
    return result;
}

bool CoreClient::resolve(Intent *intent)
{
    auto message = QDBusMessage::createMethodCall(u"org.nashi.Core"_s, u"/org/nashi/Core"_s,
        u"org.nashi.Core"_s, u"Resolve"_s);
    message << intent->kind << intent->value;
    const QDBusMessage reply = QDBusConnection::sessionBus().call(message, QDBus::Block, 3000);
    if (reply.type() != QDBusMessage::ReplyMessage)
        return false;
    const auto map = unpack<QVariantMap>(reply.arguments().value(0));
    if (!map.value(u"resolved"_s).toBool())
        return false;
    intent->kind = map.value(u"kind"_s).toString();
    intent->value = map.value(u"value"_s).toString();
    return true;
}
