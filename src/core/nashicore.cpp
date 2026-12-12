#include "nashicore.h"

#include "intentengine.h"

using namespace Qt::StringLiterals;

namespace Core {

namespace {

const QStringList Yes { u"oui"_s, u"yes"_s, u"ok"_s, u"vas-y"_s, u"confirme"_s };
const QStringList No { u"non"_s, u"no"_s, u"annule"_s, u"cancel"_s };

}

NashiCore::NashiCore(const IntentEngine *engine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
{
}

void NashiCore::add(const Capability &capability)
{
    // Un identifiant ne s'enregistre qu'une fois : le module le remplace
    for (Capability &existing : m_capabilities) {
        if (existing.id == capability.id) {
            existing = capability;
            return;
        }
    }
    m_capabilities.append(capability);
}

const Capability *NashiCore::find(const QString &kind) const
{
    for (const Capability &capability : m_capabilities) {
        if (capability.handles(kind))
            return &capability;
    }
    return nullptr;
}

QString NashiCore::question(const Capability &capability, const Intent &intent) const
{
    if (capability.question) {
        const QString text = capability.question(intent);
        if (!text.isEmpty())
            return text;
    }
    return tr("Tu veux bien que je le fasse ? (oui / non)");
}

void NashiCore::setPending(const Pending &pending)
{
    const bool changed = pending.active() != m_pending.active();
    m_pending = pending;
    if (changed)
        emit stateChanged();
}

ActionResult NashiCore::execute(const Intent &intent, bool confirmed)
{
    const Capability *capability = find(intent.kind);
    if (!capability || !capability->run) {
        ActionResult result { tr("Pour ça, passe par la barre « Demande » : je ne sais pas encore le faire ici.") };
        result.failed = true;
        emit responded(intent.kind, false, result.message);
        return result;
    }
    if (!confirmed && capability->needsConfirmation(intent)) {
        ActionResult result { question(*capability, intent) };
        result.confirm = true;
        return result;
    }
    const ActionResult result = capability->run(intent);
    emit responded(intent.kind, !result.failed, result.message);
    return result;
}

QVariantMap NashiCore::toMap(const ActionResult &result)
{
    QVariantList choices;
    for (const auto &[id, name] : result.choices)
        choices.append(QVariantMap { { u"id"_s, id }, { u"name"_s, name } });
    return {
        { u"message"_s, result.message },
        { u"failed"_s, result.failed },
        { u"opened"_s, result.opened },
        { u"confirm"_s, result.confirm },
        { u"choices"_s, choices },
        { u"choiceKind"_s, result.choiceKind },
    };
}

QVariantMap NashiCore::request(const QString &kind, const QString &value, bool confirmed)
{
    return toMap(execute({ kind, value }, confirmed));
}

QVariantList NashiCore::describeCapabilities() const
{
    QVariantList list;
    for (const Capability &capability : m_capabilities) {
        list.append(QVariantMap {
            { u"id"_s, capability.id },
            { u"title"_s, capability.title },
            { u"kinds"_s, capability.kinds },
            { u"sensitive"_s, capability.sensitive },
        });
    }
    return list;
}

QVariantMap NashiCore::runIntents(const QList<Intent> &intents)
{
    QStringList lines;
    bool opened = false;
    bool failed = false;
    Pending pending;
    for (const Intent &intent : intents) {
        m_last = intent;
        const ActionResult result = execute(intent, false);
        opened = opened || result.opened;
        failed = failed || result.failed;
        lines.append(result.message);
        if (result.confirm) {
            pending.confirm.append(intent);
        } else if (!result.choices.isEmpty()) {
            pending.choices = result.choices;
            pending.choiceKind = result.choiceKind;
            for (int i = 0; i < result.choices.size(); ++i)
                lines.append(u"%1. %2"_s.arg(QString::number(i + 1), result.choices.at(i).second));
        }
    }
    setPending(pending);
    return {
        { u"understood"_s, true },
        { u"reply"_s, lines.join(u'\n') },
        { u"awaiting"_s, pending.active() },
        { u"opened"_s, opened },
        { u"failed"_s, failed },
    };
}

QVariantMap NashiCore::answer(bool yes)
{
    const Pending pending = m_pending;
    setPending({});
    if (pending.confirm.isEmpty())
        return { { u"understood"_s, false } };
    if (!yes)
        return { { u"understood"_s, true }, { u"reply"_s, tr("D’accord, j’annule.") },
                 { u"awaiting"_s, false }, { u"opened"_s, false }, { u"failed"_s, false } };
    QStringList lines;
    bool opened = false;
    bool failed = false;
    for (const Intent &intent : pending.confirm) {
        const ActionResult result = execute(intent, true);
        opened = opened || result.opened;
        failed = failed || result.failed;
        lines.append(result.message);
    }
    return { { u"understood"_s, true }, { u"reply"_s, lines.join(u'\n') },
             { u"awaiting"_s, false }, { u"opened"_s, opened }, { u"failed"_s, failed } };
}

QVariantMap NashiCore::ask(const QString &text)
{
    const QString folded = IntentEngine::fold(text).remove(u'!').remove(u'.').remove(u',').simplified();

    // Réponse à une question de Core ; toute autre phrase l'abandonne
    if (m_pending.active()) {
        const Pending pending = m_pending;
        if (!pending.confirm.isEmpty() && (Yes.contains(folded) || No.contains(folded)))
            return answer(Yes.contains(folded));
        setPending({});
        if (!pending.choices.isEmpty()) {
            bool number = false;
            const int index = folded.toInt(&number) - 1;
            for (int i = 0; i < pending.choices.size(); ++i) {
                const auto &[id, name] = pending.choices.at(i);
                if (number ? i == index : IntentEngine::fold(name) == folded)
                    return runIntents({ { pending.choiceKind, id } });
            }
        }
    }

    QList<Intent> intents = m_engine ? m_engine->analyze(text) : QList<Intent>();
    if (intents.isEmpty())
        return { { u"understood"_s, false } };

    // « encore », « mets plutôt 40 » : la demande précédente
    for (Intent &intent : intents) {
        if (intent.kind != "again"_L1 && intent.kind != "again.value"_L1)
            continue;
        const QString last = m_last.kind.section(u'.', 0, 0);
        if (intent.kind == "again"_L1 && !last.isEmpty()) {
            intent = m_last;
        } else if (last == "volume"_L1 || last == "brightness"_L1) {
            intent = { last, QString::number(qMin(100, intent.value.toInt())) };
        } else {
            return { { u"understood"_s, true }, { u"reply"_s, tr("Je ne sais pas à quoi tu fais référence.") },
                     { u"awaiting"_s, false }, { u"opened"_s, false }, { u"failed"_s, true } };
        }
    }

    // Tout ou rien : une phrase que Core ne traite pas en entier va à Airi
    for (const Intent &intent : std::as_const(intents)) {
        if (!find(intent.kind))
            return { { u"understood"_s, false } };
    }
    return runIntents(intents);
}

}
