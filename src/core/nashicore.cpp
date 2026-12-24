#include "nashicore.h"

#include "controls.h"
#include "intentengine.h"
#include "settingspages.h"
#include "journal.h"

#include <QCoreApplication>
#include <QPointer>

#include <memory>

using namespace Qt::StringLiterals;

namespace Core {

namespace {

const QStringList Yes { u"oui"_s, u"yes"_s, u"ok"_s, u"vas-y"_s, u"confirme"_s };
const QStringList No { u"non"_s, u"no"_s, u"annule"_s, u"cancel"_s };

// Combien d'actions on peut défaire, de la plus récente à la plus ancienne
constexpr int MaxUndo = 10;

}

NashiCore::NashiCore(const IntentEngine *engine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
{
    resetOrigin();
    // Le contexte des demandes : « annule » défait la dernière action
    Capability context;
    context.id = u"core.context"_s;
    context.title = tr("Contexte");
    context.kinds = { u"undo"_s };
    context.runLater = [this](const Intent &, const Reply &done) {
        const ActionResult result = undo(done);
        if (!result.later)
            done(result);
    };
    context.answer = [this](const Intent &) {
        const bool any = !m_undo.isEmpty();
        return QVariantList { QVariantMap {
            { u"glyph"_s, u"action-run"_s },
            { u"title"_s, any ? tr("Annuler : %1").arg(lastUndoable()) : tr("Rien à annuler") },
            { u"subtitle"_s, QString() },
            { u"kind"_s, any ? u"undo"_s : QString() },
            { u"value"_s, QString() },
            { u"ui"_s, QString() },
        } };
    };
    add(context);

    // « montre le volume », depuis Airi ou D-Bus : le contrôle apparaît
    Capability controls;
    controls.id = u"core.controls"_s;
    controls.title = tr("Interface éphémère");
    controls.kinds = { u"control"_s };
    controls.run = [this](const Intent &intent) {
        const QVariantMap shown = control(intent.value);
        if (!showControl(intent.value))
            return ActionResult { tr("Je ne sais pas régler « %1 ».").arg(intent.value), {}, false, true };
        const QString words = Controls::summary(shown.value(u"parts"_s).toList());
        return ActionResult { words.isEmpty() ? shown.value(u"title"_s).toString()
                                              : u"%1 : %2"_s.arg(shown.value(u"title"_s).toString(), words) };
    };
    controls.answer = [this](const Intent &intent) {
        const QVariantMap shown = control(intent.value);
        if (shown.value(u"parts"_s).toList().isEmpty())
            return QVariantList {};
        return QVariantList { QVariantMap {
            { u"glyph"_s, u"action-run"_s },
            { u"title"_s, shown.value(u"title"_s) },
            { u"subtitle"_s, Controls::summary(shown.value(u"parts"_s).toList()) },
            { u"kind"_s, QString() },
            { u"value"_s, QString() },
            { u"ui"_s, u"control:"_s + shown.value(u"name"_s).toString() },
        } };
    };
    add(controls);
}

void NashiCore::resetOrigin()
{
    m_origin = { Journal::Who::Airi, Journal::Why::Asked };
}

// Ce qui ne fait que montrer ou répondre n'est pas écrit au journal
bool NashiCore::reading(const QString &kind)
{
    static const QStringList kinds {
        u"undo"_s, u"time"_s, u"agenda"_s, u"system"_s, u"wifi"_s, u"panel."_s, u"control"_s, u"journal."_s,
        u"memory.when"_s, u"memory.find"_s, u"note.list"_s, u"note.find"_s, u"spatial.list"_s,
        u"photos.recent"_s, u"disks"_s, u"torrents"_s, u"activity.list"_s, u"object.show"_s, u"files.find"_s,
        u"calculate"_s, u"pdfsearch"_s, u"pdfpage"_s, u"table.count"_s, u"table.filter"_s,
        u"store.open"_s, u"store.find"_s, u"store.show.id"_s,
    };
    return Capability::matchesAny(kinds, kind);
}

void NashiCore::refuse(const Intent &intent, const QString &program, const QString &why, const QString &text)
{
    if (!m_journal)
        return;
    Journal::Entry entry;
    entry.who = Journal::Who::Core;
    entry.subject = program;
    entry.what = text;
    entry.kind = intent.kind;
    entry.value = intent.value;
    entry.why = why;
    entry.refused = true;
    m_journal->record(entry);
}

QVariantMap NashiCore::set(const QString &kind, const QString &value, bool confirmed)
{
    m_direct = true;
    const ActionResult result = execute({ kind, value }, confirmed);
    m_direct = false;
    return toMap(result);
}

QVariantMap NashiCore::undoEntry(qint64 id)
{
    const Journal::Entry *found = m_journal ? m_journal->entry(id) : nullptr;
    if (!found || found->undoKind.isEmpty() || found->undone || found->refused)
        return toMap(ActionResult { tr("Cette ligne ne se défait pas."), {}, false, true });
    const Intent back { found->undoKind, found->undoValue };
    m_undoing = true;
    const auto undone = [this, id](const ActionResult &result) {
        if (result.failed)
            return result;
        m_journal->markUndone(id);
        m_undo.removeIf([id](const Undo &undo) { return undo.entry == id; });
        touch();
        return ActionResult { tr("C’est défait. %1").arg(result.message) };
    };
    const ActionResult result = start(back, true, undone);
    m_undoing = false;
    return toMap(result.later ? result : undone(result));
}

QString NashiCore::controlName(const QString &name) const
{
    const QString wanted = IntentEngine::fold(name.simplified());
    for (const Capability &capability : m_capabilities) {
        for (const Capability::Control &declared : capability.controls) {
            if (IntentEngine::fold(declared.name) == wanted)
                return declared.name;
        }
    }
    return {};
}

QVariantMap NashiCore::control(const QString &name) const
{
    const QString found = controlName(name);
    QString title;
    QVariantList parts;
    for (const Capability &capability : m_capabilities) {
        if (!capability.control)
            continue;
        for (const Capability::Control &declared : capability.controls) {
            if (declared.name != found)
                continue;
            if (title.isEmpty())
                title = declared.title;
            parts += capability.control(found);
        }
    }
    return { { u"name"_s, found }, { u"title"_s, title }, { u"parts"_s, parts } };
}

QString NashiCore::controlFor(const QString &kind) const
{
    for (const Capability &capability : m_capabilities) {
        for (const Capability::Control &declared : capability.controls) {
            if (Capability::matchesAny(declared.kinds, kind))
                return declared.name;
        }
    }
    return {};
}

QVariantList NashiCore::controlList() const
{
    QVariantList list;
    QStringList seen;
    for (const Capability &capability : m_capabilities) {
        for (const Capability::Control &declared : capability.controls) {
            if (seen.contains(declared.name))
                continue;
            seen.append(declared.name);
            list.append(QVariantMap { { u"name"_s, declared.name }, { u"title"_s, declared.title } });
        }
    }
    return list;
}

void NashiCore::prepareControl(const QString &name) const
{
    for (const Capability &capability : m_capabilities) {
        if (!capability.prepare)
            continue;
        bool declares = capability.prepareAnyControl;
        for (const Capability::Control &declared : capability.controls)
            declares = declares || declared.name == name;
        if (declares)
            capability.prepare({ u"control"_s, name });
    }
}

bool NashiCore::showControl(const QString &name)
{
    const QString found = controlName(name);
    if (found.isEmpty() || control(found).value(u"parts"_s).toList().isEmpty())
        return false;
    prepareControl(found);
    emit controlRequested(found);
    return true;
}

QVariantMap NashiCore::adjust(const QString &kind, const QString &value)
{
    const Capability *capability = find(kind);
    // Un geste ne fait jamais ce qui demande un oui
    if (!capability || !capability->run || capability->needsConfirmation({ kind, value }))
        return toMap(ActionResult { tr("Ce réglage ne se glisse pas."), {}, false, true });
    const ActionResult result = capability->run({ kind, value });
    if (!result.failed) {
        // Seule la première valeur du geste garde de quoi revenir en arrière
        if (m_gesture != kind && !result.undoKind.isEmpty()) {
            m_undo.append({ result.message, { result.undoKind, result.undoValue } });
            while (m_undo.size() > MaxUndo)
                m_undo.removeFirst();
        } else if (m_gesture == kind && !m_undo.isEmpty()) {
            m_undo.last().label = result.message;
        }
        m_gesture = kind;
        m_last = { kind, value };
        touch();
    }
    return toMap(result);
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

ActionResult NashiCore::undo(const Reply &done)
{
    if (m_undo.isEmpty())
        return { tr("Je n’ai rien à annuler."), {}, false, true };
    const Undo last = m_undo.takeLast();
    const auto undone = [this, last](const ActionResult &result) {
        touch();
        if (result.failed)
            return result;
        if (m_journal && last.entry)
            m_journal->markUndone(last.entry);
        return ActionResult { tr("C’est annulé. %1").arg(result.message), {}, result.opened };
    };
    m_undoing = true;
    const ActionResult result = start(last.intent, true, [undone, done](const ActionResult &late) {
        const ActionResult told = undone(late);
        if (done)
            done(told);
    });
    m_undoing = false;
    return result.later ? result : undone(result);
}

QString NashiCore::confirmationFor(const Intent &intent) const
{
    const Capability *capability = find(intent.kind);
    return capability && capability->needsConfirmation(intent) ? question(*capability, intent) : QString();
}

bool NashiCore::resolve(Intent *intent)
{
    // « mets le focus dessus » : l'application de la demande précédente
    if (intent->value == "@previous"_L1) {
        if (!m_last.kind.startsWith("app."_L1) && !m_last.kind.startsWith("spatial."_L1))
            return false;
        if (m_last.value.isEmpty() || m_last.value == "@previous"_L1)
            return false;
        intent->value = m_last.value;
        return true;
    }
    if (intent->kind != "again"_L1 && intent->kind != "again.value"_L1)
        return true;
    const QString last = m_last.kind.section(u'.', 0, 0);
    if (intent->kind == "again"_L1 && !last.isEmpty()) {
        *intent = m_last;
        return true;
    }
    if (last == "volume"_L1 || last == "brightness"_L1) {
        *intent = { last, QString::number(qMin(100, intent->value.toInt())) };
        return true;
    }
    return false;
}

void NashiCore::touch()
{
    ++m_revision;
    emit revisionChanged();
}

QVariantList NashiCore::answers(const QString &kind, const QString &value) const
{
    const Capability *capability = find(kind);
    if (!capability || !capability->answer)
        return {};
    return withConfirmation(capability->answer({ kind, value }));
}

QVariantList NashiCore::withConfirmation(QVariantList rows) const
{
    for (QVariant &entry : rows) {
        QVariantMap row = entry.toMap();
        const QString action = row.value(u"kind"_s).toString();
        const Capability *target = action.isEmpty() ? nullptr : find(action);
        row.insert(u"confirm"_s, target && target->needsConfirmation({ action, row.value(u"value"_s).toString() }));
        entry = row;
    }
    return rows;
}

QVariantList NashiCore::suggestions(const QString &text, bool last) const
{
    QVariantList rows;
    for (const Capability &capability : m_capabilities) {
        const auto &source = last ? capability.offer : capability.suggest;
        if (source)
            rows.append(source(text));
    }
    return withConfirmation(rows);
}

void NashiCore::prepare(const QString &kind, const QString &value) const
{
    const Capability *capability = find(kind);
    if (capability && capability->prepare)
        capability->prepare({ kind, value });
}

void NashiCore::executeLater(const Intent &intent, bool confirmed, const Reply &done)
{
    const ActionResult result = start(intent, confirmed, done);
    if (!result.later)
        done(result);
}

ActionResult NashiCore::start(const Intent &intent, bool confirmed, const Reply &done)
{
    // Une demande ordinaire termine le geste en cours
    m_gesture.clear();
    const Capability *capability = find(intent.kind);
    if (!capability || (!capability->run && !capability->runLater)) {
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
    const Context context { m_origin, m_undoing, m_direct, m_depth };
    if (!capability->runLater) {
        ++m_depth;
        const ActionResult result = capability->run(intent);
        --m_depth;
        conclude(intent, result, context);
        return result;
    }

    // La réponse peut arriver pendant l'appel ou bien après
    struct Call {
        bool returned = false;
        bool finished = false;
        ActionResult result;
    };
    const auto call = std::make_shared<Call>();
    const QString patience = capability->waiting ? capability->waiting(intent) : QString();
    ++m_depth;
    capability->runLater(intent, [core = QPointer(this), call, intent, context, done](const ActionResult &result) {
        if (call->finished || !core)
            return;
        call->finished = true;
        call->result = result;
        if (!call->returned)
            return;
        --core->m_working;
        Context late = context;
        late.late = true;
        core->conclude(intent, result, late);
        if (done)
            done(result);
        if (core)
            emit core->workingChanged();
    });
    --m_depth;
    call->returned = true;
    if (call->finished) {
        conclude(intent, call->result, context);
        return call->result;
    }
    if (intent.kind != "undo"_L1)
        m_last = intent;
    ++m_working;
    emit workingChanged();
    ActionResult result { patience.isEmpty() ? tr("Je m’en occupe…") : patience };
    result.later = true;
    emit waiting(intent.kind, result.message);
    return result;
}

void NashiCore::conclude(const Intent &intent, const ActionResult &result, const Context &context)
{
    if (!result.failed && intent.kind != "undo"_L1) {
        // « encore » parle de la dernière demande faite, pas de la dernière finie
        if (!context.late)
            m_last = intent;
        qint64 entry = 0;
        // Une demande faite par une autre (« note ça » → note.add) n'est écrite qu'une fois
        if (m_journal && context.depth == 0 && !context.undoing && !context.direct && !reading(intent.kind)
            && !result.confirm) {
            Journal::Entry line;
            line.who = context.origin.who;
            line.why = context.origin.why;
            line.what = result.message;
            line.kind = intent.kind;
            line.value = intent.value;
            line.undoKind = result.undoKind;
            line.undoValue = result.undoValue;
            entry = m_journal->record(line);
        }
        if (!context.undoing && !result.undoKind.isEmpty()) {
            m_undo.append({ result.message, { result.undoKind, result.undoValue }, entry });
            while (m_undo.size() > MaxUndo)
                m_undo.removeFirst();
        }
        touch();
    }
    emit responded(intent.kind, !result.failed, result.message);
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
        { u"later"_s, result.later },
    };
}

QVariantMap NashiCore::request(const QString &kind, const QString &value, bool confirmed)
{
    return toMap(execute({ kind, value }, confirmed));
}

QVariantList NashiCore::settingsPages() const
{
    QVariantList pages;
    for (const SettingsPage &page : Core::settingsPages()) {
        pages.append(QVariantMap { { u"id"_s, QLatin1StringView(page.id) }, { u"glyph"_s, QLatin1StringView(page.icon) },
                                   { u"title"_s, QCoreApplication::translate("SystemCapabilities", page.title) } });
    }
    return pages;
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
            { u"controls"_s, [&capability] {
                 QStringList names;
                 for (const Capability::Control &declared : capability.controls)
                     names.append(declared.name);
                 return names;
             }() },
        });
    }
    return list;
}

QVariantMap NashiCore::runIntents(const QList<Intent> &intents, bool confirmed)
{
    QStringList lines;
    bool opened = false;
    bool failed = false;
    Pending pending;
    for (qsizetype at = 0; at < intents.size(); ++at) {
        const Intent &intent = intents.at(at);
        // Un résultat qui viendra plus tard : la suite l'attend
        const ActionResult result = start(intent, confirmed,
            [this, rest = intents.mid(at + 1), confirmed](const ActionResult &late) {
                if (late.failed)
                    return;
                if (!late.choices.isEmpty()) {
                    Pending latePending;
                    latePending.choices = late.choices;
                    latePending.choiceKind = late.choiceKind;
                    // Sans remplacer une question posée entre-temps
                    if (!m_pending.active())
                        setPending(latePending);
                } else if (!rest.isEmpty()) {
                    runIntents(rest, confirmed);
                }
            });
        opened = opened || result.opened;
        failed = failed || result.failed;
        lines.append(result.message);
        if (result.confirm) {
            // Le reste attend lui aussi : « ferme tout et ouvre Steam » ne doit
            // pas ouvrir Steam avant que tout soit fermé
            for (qsizetype later = at; later < intents.size(); ++later) {
                pending.confirm.append(intents.at(later));
                if (later > at) {
                    const QString asked = confirmationFor(intents.at(later));
                    if (!asked.isEmpty())
                        lines.append(asked);
                }
            }
            break;
        }
        if (!result.choices.isEmpty()) {
            pending.choices = result.choices;
            pending.choiceKind = result.choiceKind;
            for (int i = 0; i < result.choices.size(); ++i)
                lines.append(u"%1. %2"_s.arg(QString::number(i + 1), result.choices.at(i).second));
        }
        if (result.later)
            break;
        // Une étape manquée : la suite n'a plus de sens
        if (result.failed) {
            if (at + 1 < intents.size())
                lines.append(tr("Je m’arrête là."));
            break;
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
    return runIntents(pending.confirm, true);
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
        if (!resolve(&intent))
            return { { u"understood"_s, true }, { u"reply"_s, tr("Je ne sais pas à quoi tu fais référence.") },
                     { u"awaiting"_s, false }, { u"opened"_s, false }, { u"failed"_s, true } };
    }

    // Tout ou rien : une phrase que Core ne traite pas en entier va à Airi
    for (const Intent &intent : std::as_const(intents)) {
        if (!find(intent.kind))
            return { { u"understood"_s, false } };
    }
    return runIntents(intents);
}

}
