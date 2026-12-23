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

// Ce que le programme veut faire. La question de la capacité n'est écrite que
// pour ses demandes sensibles ; pour les autres, les mots du journal
QString questionFor(const Capability &capability, const Intent &strict)
{
    if (capability.question && capability.needsConfirmation(strict)) {
        const QString text = withoutYesNo(capability.question(strict));
        if (!text.isEmpty())
            return text;
    }
    const QString text = Journal::describe(strict.kind, strict.value);
    return text.isEmpty() ? Permissions::tr("Utiliser « %1 » ?").arg(capability.title)
                          : Permissions::tr("%1 ?").arg(text);
}

// La demande et sa valeur sur une ligne, sans caractère invisible qui la
// ferait lire autrement
QString detailFor(const Intent &intent)
{
    QString text;
    const QString whole = intent.kind + u' ' + intent.value;
    for (const QChar c : whole) {
        if (c.isSpace())
            text += u' ';
        else if (c.category() != QChar::Other_Control && c.category() != QChar::Other_Format)
            text += c;
    }
    text = text.simplified();
    // Le début et la fin : un long début ne cache pas la destination
    constexpr int Longest = 300;
    if (text.size() > Longest)
        text = text.left(Longest / 2) + u" … "_s + text.right(Longest / 2);
    return text;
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

const QStringList &Permissions::harmless()
{
    // Des noms entiers, jamais un début (« volume. ») : une nouvelle demande
    // ne doit pas s'y glisser. tst_permissions garde la même liste
    static const QStringList kinds {
        u"volume"_s, u"volume.up"_s, u"volume.down"_s, u"mute.on"_s, u"mute.off"_s, u"mic.off"_s,
        u"brightness"_s, u"brightness.up"_s, u"brightness.down"_s,
        u"theme.dark"_s, u"theme.light"_s, u"theme.auto"_s, u"accent"_s,
        u"nightlight.on"_s, u"nightlight.off"_s,
        u"playpause"_s, u"media.play"_s, u"media.pause"_s, u"media.next"_s, u"media.previous"_s,
        u"time"_s, u"calculate"_s,
        u"app.open"_s, u"settings.page"_s, u"store.open"_s, u"store.find"_s, u"store.show.id"_s,
    };
    return kinds;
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
    // Le « oui » d'un autre programme ne vaut rien. Sa demande compte comme
    // incertaine, à la manière d'une phrase mal tapée, et tout ce qui n'est
    // pas dans la liste sans danger demande l'accord
    Intent strict = intent;
    strict.corrected = true;
    const Capability *capability = m_core->find(intent.kind);
    if (!capability || (harmless().contains(intent.kind) && !capability->needsConfirmation(strict))) {
        done(NashiCore::toMap(runAs(caller, Journal::Why::Harmless, intent, false)));
        return;
    }
    const QString question = questionFor(*capability, strict);
    if (!caller.known()) {
        m_core->refuse(intent, QString(), Journal::Why::UnknownCaller,
                       tr("a refusé une demande d’un programme inconnu : %1").arg(question));
        done(refusal(tr("Refusé : je ne sais pas quel programme le demande.")));
        return;
    }
    if (caller.lasting && m_store->allowed(caller.program, capability->id)) {
        done(NashiCore::toMap(runAs(caller, Journal::Why::AllowedBefore, intent, true)));
        return;
    }
    m_queue.append({ caller, intent, capability->id, capability->title,
                     question, detailFor(intent), done });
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
    if (decision == Always && !request.caller.lasting)
        decision = Once;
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
