#include "permissions.h"

#include "journal.h"

#include <QRegularExpression>

using namespace Qt::StringLiterals;

namespace Core {

namespace {

// Une minute pour répondre ; au-delà, c'est non
constexpr int Timeout = 60 * 1000;

// « Éteindre l’ordinateur ? (oui / non) » : la fenêtre a ses propres boutons
QString withoutYesNo(QString question)
{
    static const QRegularExpression yesNo(u"\\s*\\((?:oui / non|yes / no)\\)\\s*$"_s);
    return question.remove(yesNo).trimmed();
}

}

Permissions::Permissions(NashiCore *core, PermissionStore *store, QObject *parent)
    : QObject(parent)
    , m_core(core)
    , m_store(store)
{
    m_timeout.setSingleShot(true);
    m_timeout.setInterval(Timeout);
    connect(&m_timeout, &QTimer::timeout, this, [this] { answer(Deny); });
}

// La demande d'un autre programme : le journal dit qui, et pourquoi c'est permis
ActionResult Permissions::runAs(const Caller &caller, const QString &why, const Intent &intent, bool confirmed)
{
    const NashiCore::Origin before = m_core->origin();
    m_core->setOrigin({ caller.name.isEmpty() ? Journal::Who::Program : caller.name, why });
    const ActionResult result = m_core->execute(intent, confirmed);
    m_core->setOrigin(before);
    return result;
}

QVariantMap Permissions::refusal(const QString &message)
{
    ActionResult result { message };
    result.failed = true;
    QVariantMap map = NashiCore::toMap(result);
    map.insert(u"denied"_s, true);
    return map;
}

void Permissions::run(const Caller &caller, const Intent &intent, bool confirmed, const Done &done)
{
    if (caller.trusted) {
        done(NashiCore::toMap(m_core->execute(intent, confirmed)));
        return;
    }
    // Le « oui » d'un autre programme ne vaut rien : seule la capacité décide.
    // Sa demande compte comme incertaine, à la manière d'une phrase mal tapée :
    // fermer une application ou toucher à la session demande aussi l'accord
    Intent strict = intent;
    strict.corrected = true;
    const Capability *capability = m_core->find(intent.kind);
    if (!capability || !capability->needsConfirmation(strict)) {
        done(NashiCore::toMap(runAs(caller, Journal::Why::Harmless, intent, false)));
        return;
    }
    if (!caller.known()) {
        m_core->refuse(intent, QString(), Journal::Why::UnknownCaller,
                       tr("a refusé une demande d’un programme inconnu : %1").arg(withoutYesNo(m_core->confirmationFor(strict))));
        done(refusal(tr("Refusé : je ne sais pas quel programme le demande.")));
        return;
    }
    if (m_store->allowed(caller.program, capability->id)) {
        done(NashiCore::toMap(runAs(caller, Journal::Why::AllowedBefore, intent, true)));
        return;
    }
    m_queue.append({ caller, intent, capability->id, capability->title,
                     withoutYesNo(m_core->confirmationFor(strict)), done });
    if (m_queue.size() == 1)
        show();
    else
        emit changed();
}

void Permissions::show()
{
    if (m_queue.isEmpty())
        m_timeout.stop();
    else
        m_timeout.start();
    emit changed();
}

void Permissions::answer(int decision)
{
    if (m_queue.isEmpty())
        return;
    const Request request = m_queue.takeFirst();
    QVariantMap result;
    if (decision == Once || decision == Always) {
        if (decision == Always)
            m_store->allow(request.caller.program, request.caller.name, request.capability, request.title);
        result = NashiCore::toMap(runAs(request.caller, decision == Always ? Journal::Why::AllowedAlways
                                                                         : Journal::Why::AllowedOnce,
                                        request.intent, true));
    } else {
        m_core->refuse(request.intent, request.caller.name, Journal::Why::NotAllowed,
                       tr("a refusé à « %1 » : %2").arg(request.caller.name, request.question));
        result = refusal(tr("Refusé : tu n’as pas autorisé « %1 » à le faire.").arg(request.caller.name));
    }
    show();
    request.done(result);
}

}
