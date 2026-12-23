#include "airiremote.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QVariantMap>

using namespace Qt::StringLiterals;

AiriRemote::AiriRemote(QObject *parent)
    : QObject(parent)
{
}

void AiriRemote::set(const QString &asked, const QString &reply, bool awaiting, bool thinking)
{
    m_asked = asked;
    m_reply = reply;
    m_awaiting = awaiting;
    m_thinking = thinking;
    emit changed();
}

void AiriRemote::clear()
{
    ++m_generation;
    set({}, {}, false);
}

void AiriRemote::ask(const QString &text)
{
    const quint64 generation = ++m_generation;
    set(text, tr("Airi réfléchit…"), false, true);

    auto message = QDBusMessage::createMethodCall(u"org.nashi.Airi"_s, u"/org/nashi/Airi"_s,
        u"org.nashi.Airi"_s, u"Ask"_s);
    message << text;
    // Large : le premier appel démarre Airi, et elle attend Core (coreclient.cpp)
    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::sessionBus().asyncCall(message, 75000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, text, generation] {
        watcher->deleteLater();
        if (generation != m_generation)
            return;
        if (watcher->isError()) {
            set(text, tr("Airi n’est pas disponible."), false);
            return;
        }
        const auto answer = qdbus_cast<QVariantMap>(watcher->reply().arguments().value(0));
        set(text, answer.value(u"reply"_s).toString(), answer.value(u"awaiting"_s).toBool());
        if (answer.value(u"opened"_s).toBool())
            emit opened();
    });
}
