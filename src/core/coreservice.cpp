#include "coreservice.h"

#include "language.h"
#include "permissions.h"

#include <QDBusConnection>
#include <QDBusMessage>

using namespace Qt::StringLiterals;

namespace Core {

CoreService::CoreService(NashiCore *core, Permissions *permissions, const QStringList &trusted, QObject *parent)
    : QObject(parent)
    , m_core(core)
    , m_permissions(permissions)
    , m_trusted(trusted)
{
    connect(core, &NashiCore::responded, this,
            [this](const QString &kind, bool ok) { emit Responded(kind, ok); });
}

bool CoreService::publish()
{
    auto bus = QDBusConnection::sessionBus();
    return bus.registerObject(QLatin1String(Path), this,
               QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals)
        && bus.registerService(QLatin1String(Name));
}

Caller CoreService::caller() const
{
    if (!calledFromDBus()) {
        Caller self;
        self.trusted = true;
        return self;
    }
    Caller caller = Caller::fromBus(connection(), message().service());
    caller.trusted = caller.isOneOf(m_trusted);
    return caller;
}

QVariantMap CoreService::Run(const QString &kind, const QString &value, bool corrected, bool confirmed)
{
    Intent intent { kind, value };
    intent.corrected = corrected;
    const Caller from = caller();
    if (!calledFromDBus())
        return NashiCore::toMap(m_core->execute(intent, confirmed));

    // La réponse part quand Permissions a tranché, peut-être bien plus tard
    setDelayedReply(true);
    const QDBusMessage request = message();
    QDBusConnection bus = connection();
    m_permissions->run(from, intent, confirmed, [request, bus](const QVariantMap &result) mutable {
        bus.send(request.createReply(QVariant(result)));
    });
    return {};
}

QVariantMap CoreService::Resolve(const QString &kind, const QString &value)
{
    if (!caller().trusted)
        return { { u"resolved"_s, false }, { u"kind"_s, kind }, { u"value"_s, value } };
    Intent intent { kind, value };
    const bool resolved = m_core->resolve(&intent);
    return { { u"resolved"_s, resolved }, { u"kind"_s, intent.kind }, { u"value"_s, intent.value } };
}

QVariantMap CoreService::Ask(const QString &text)
{
    if (!caller().trusted) {
        return { { u"understood"_s, true }, { u"awaiting"_s, false }, { u"opened"_s, false },
                 { u"failed"_s, true }, { u"denied"_s, true },
                 { u"reply"_s, tr("Réservé aux composants de Nashi : utilise Run.") } };
    }
    return m_core->ask(text);
}

QVariantMap CoreService::Answer(bool yes)
{
    if (!caller().trusted)
        return { { u"understood"_s, false }, { u"denied"_s, true } };
    return m_core->answer(yes);
}

QVariantList CoreService::Capabilities()
{
    return m_core->describeCapabilities();
}

QString CoreService::Language()
{
    return Nashi::interfaceLanguage();
}

QStringList CoreService::Languages()
{
    return Nashi::interfaceLanguages();
}

bool CoreService::SetLanguage(const QString &code)
{
    // Rien de sensible : la langue des fenêtres de Nashi, que l'utilisateur
    // remet d'un geste. Aucune question, quel que soit l'appelant.
    if (code == Nashi::interfaceLanguage())
        return true;
    if (!Nashi::writeInterfaceLanguage(code))
        return false;
    emit LanguageChanged(code);
    return true;
}

}
