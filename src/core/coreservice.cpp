#include "coreservice.h"

#include <QDBusConnection>

using namespace Qt::StringLiterals;

namespace Core {

CoreService::CoreService(NashiCore *core, QObject *parent)
    : QObject(parent)
    , m_core(core)
{
    connect(core, &NashiCore::responded, this, &CoreService::Responded);
}

bool CoreService::publish()
{
    auto bus = QDBusConnection::sessionBus();
    return bus.registerObject(QLatin1String(Path), this,
               QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals)
        && bus.registerService(QLatin1String(Name));
}

QVariantMap CoreService::Run(const QString &kind, const QString &value, bool corrected, bool confirmed)
{
    Intent intent { kind, value };
    intent.corrected = corrected;
    const ActionResult result = m_core->execute(intent, confirmed);
    return NashiCore::toMap(result);
}

QVariantMap CoreService::Resolve(const QString &kind, const QString &value)
{
    Intent intent { kind, value };
    const bool resolved = m_core->resolve(&intent);
    return { { u"resolved"_s, resolved }, { u"kind"_s, intent.kind }, { u"value"_s, intent.value } };
}

QVariantMap CoreService::Ask(const QString &text)
{
    return m_core->ask(text);
}

QVariantMap CoreService::Answer(bool yes)
{
    return m_core->answer(yes);
}

QVariantList CoreService::Capabilities()
{
    return m_core->describeCapabilities();
}

}
