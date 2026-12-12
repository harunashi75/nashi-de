#include "airiservice.h"

#include "caller.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>

using namespace Qt::StringLiterals;

AiriService::AiriService(Assistant *assistant, const QStringList &desktop, QObject *parent)
    : QObject(parent)
    , m_assistant(assistant)
    , m_desktop(desktop)
{
}

QVariantMap AiriService::Ask(const QString &text)
{
    if (calledFromDBus() && !Core::Caller::fromBus(connection(), message().service()).isOneOf(m_desktop)) {
        return { { u"reply"_s, QCoreApplication::translate("AiriService",
                       "Je n’écoute que la barre « Demande » de Nashi.") },
                 { u"awaiting"_s, false }, { u"opened"_s, false }, { u"denied"_s, true } };
    }
    return m_assistant->ask(text);
}

void AiriService::Show()
{
    emit showRequested();
}
