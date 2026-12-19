#include "assistant.h"

#include "reminders.h"
#include "learnedphrases.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QLocale>
#include <QSaveFile>

using namespace Qt::StringLiterals;

namespace {

// Titres donnés par défaut, y compris par Airi Mini
bool isDefaultTitle(const QString &title)
{
    return title == "Nouvelle conversation"_L1 || title == "New conversation"_L1
        || title == AiriStore::newSession().value("title"_L1).toString();
}

QString moment(const QDateTime &when)
{
    return QLocale().toString(when.toLocalTime(), u"dddd d MMMM, HH:mm"_s);
}

// « retiens ceci : … » vaut « /retiens … ». Vide : message ordinaire
QString asCommand(const QString &text)
{
    const qsizetype colon = text.indexOf(u':');
    if (colon > 0) {
        const QString head = text.left(colon).trimmed().toCaseFolded();
        const QString rest = text.mid(colon + 1).trimmed();
        if (head == "retiens ceci"_L1 || head == "remember this"_L1)
            return u"/retiens "_s + rest;
        if (head == "oublie ceci"_L1 || head == "forget this"_L1)
            return u"/oublie "_s + rest;
    }
    if (IntentEngine::isCommand(text))
        return text;
    // « /inconnue » : une commande qui n'existe pas, on le dit. Mais
    // « /home/haru/Downloads » ou « /home » sont des chemins, que la ligne ouvre
    const QString word = text.section(u' ', 0, 0);
    const bool singleWord = text.startsWith(u'/') && word.indexOf(u'/', 1) < 0;
    return singleWord && !QFileInfo::exists(text.trimmed()) ? text : QString();
}

}

Assistant::Assistant(const QString &directory, Actions *actions, QObject *parent)
    : QObject(parent)
    , m_directory(directory)
    , m_store(directory)
    , m_actions(actions)
{
    // Ce qu'Airi a appris de toi : le même fichier pour le bureau et Réglages
    m_engine.setLearnedFile(directory + u"/learned.json"_s);
}

bool Assistant::learnable(const Intent &intent)
{
    return !intent.kind.isEmpty() && intent.value != "@previous"_L1 && intent.kind != "greet"_L1
        && intent.kind != "thanks"_L1 && !intent.kind.startsWith("talk."_L1)
        && !intent.kind.startsWith("reminder"_L1) && !intent.kind.startsWith("again"_L1)
        && intent.kind != "workspace.prepare"_L1 && intent.kind != "undo"_L1
        // Ça se demande en toutes lettres, ça ne se devine pas
        && intent.kind != "session.reboot"_L1 && intent.kind != "session.poweroff"_L1;
}

bool Assistant::learn(const QString &phrase, const Intent &intent)
{
    if (!learnable(intent))
        return false;
    const bool ok = LearnedPhrases(m_directory + u"/learned.json"_s)
        .add({ phrase, intent.kind, intent.value });
    if (ok)
        m_engine.reloadLearned();
    return ok;
}

QString Assistant::offerToLearn(const QString &session, const QString &text, const Voice::Character &self)
{
    m_pending = { session, {}, {}, {}, text.simplified() };
    QStringList lines { m_voice.say(u"unknown"_s, self) + u' '
        + tr("Redis-le autrement, ou choisis ce que tu voulais : je m’en souviendrai.") };
    const auto choices = LearnedPhrases::choices();
    for (int i = 0; i < choices.size(); ++i)
        lines.append(u"%1. %2"_s.arg(QString::number(i + 1), choices.at(i).label));
    return lines.join(u'\n');
}

std::pair<QString, bool> Assistant::learnFrom(const QString &session, const QString &phrase, const QString &text,
    const QString &folded, const Voice::Character &self)
{
    static const QStringList nothing { u"non"_s, u"no"_s, u"rien"_s, u"nothing"_s, u"annule"_s, u"cancel"_s };
    if (nothing.contains(folded))
        return { m_voice.say(u"cancelled"_s, self), true };

    // Un numéro de la liste
    bool number = false;
    const int index = folded.toInt(&number) - 1;
    const auto choices = LearnedPhrases::choices();
    Intent chosen;
    QString label;
    if (number && index >= 0 && index < choices.size()) {
        chosen = { choices.at(index).kind, choices.at(index).value };
        label = choices.at(index).label;
    } else if (!number) {
        // Ou la même demande, dite autrement : celle-là, Airi la comprend
        const QList<Intent> understood = m_engine.analyze(text);
        if (understood.size() != 1 || !learnable(understood.first()))
            return { {}, false };
        chosen = understood.first();
        label = text.simplified();
    } else {
        return { {}, false };
    }

    bool failed = false;
    QString answer = perform(session, chosen, &failed);
    if (!failed && learn(phrase, chosen))
        answer += u'\n' + tr("Je retiens : « %1 » veut dire « %2 ».").arg(phrase, label);
    return { answer, true };
}

bool Assistant::finish(bool ok)
{
    m_error = ok ? QString() : m_store.error();
    ++m_revision;
    emit changed();
    return ok;
}

QString Assistant::name()
{
    QJsonObject identity;
    m_store.readProfile(u"identity"_s, &identity);
    const QString name = identity.value("name"_L1).toString().trimmed();
    return name.isEmpty() ? u"Airi"_s : name;
}

// Profil « nom »/« name », sinon la première façon de l'appeler
QString Assistant::userName()
{
    QJsonObject profile;
    m_store.readProfile(u"user_profile"_s, &profile);
    for (const auto key : { "nom"_L1, "name"_L1 }) {
        const QString name = profile.value(key).toString().trimmed();
        if (!name.isEmpty())
            return name;
    }
    QJsonObject identity;
    m_store.readProfile(u"identity"_s, &identity);
    return identity.value("communication"_L1).toObject()
        .value("address_user_as"_L1).toArray().first().toString();
}

QVariantList Assistant::sessions(const QString &query)
{
    return m_store.sessions(query).toVariantList();
}

QVariantList Assistant::messages(const QString &id)
{
    QJsonObject session;
    if (id.isEmpty() || !m_store.readSession(id, &session))
        return {};
    return session.value("messages"_L1).toArray().toVariantList();
}

Voice::Character Assistant::character()
{
    // Absents ou illisibles : Airi reste sobre
    QJsonObject personality;
    QJsonObject mood;
    QJsonObject relationship;
    m_store.readProfile(u"personality"_s, &personality);
    m_store.readProfile(u"mood"_s, &mood);
    m_store.readProfile(u"relationship"_s, &relationship);
    Voice::Character result = Voice::character(personality, mood, relationship);
    result.sessionMood = m_sessionMood;
    result.user = userName();
    result.name = name();
    return result;
}

QString Assistant::perform(const QString &session, const Intent &intent, bool *failed, bool confirmed)
{
    if (!m_actions)
        return tr("Je ne peux pas agir sur le système ici.");
    const ActionResult result = confirmed ? m_actions->runConfirmed(intent) : m_actions->run(intent);
    // Nashi Core exige un oui que la conversation n'a pas encore demandé
    if (result.confirm) {
        m_pending = { session, { intent }, {}, {} };
        return result.message;
    }
    if (failed)
        *failed = result.failed;
    m_opened = m_opened || result.opened;
    QStringList lines { result.message };
    if (!result.choices.isEmpty()) {
        m_pending = { session, {}, result.choices, result.choiceKind };
        for (int i = 0; i < result.choices.size(); ++i)
            lines.append(u"%1. %2"_s.arg(QString::number(i + 1), result.choices.at(i).second));
    }
    return lines.join(u'\n');
}

QString Assistant::reply(const QString &session, const QString &text)
{
    const QString folded = IntentEngine::fold(text).remove(u'!').remove(u'.').remove(u',').simplified();
    const Voice::Character self = character();

    // Réponse à une question d'Airi. Toute autre phrase l'abandonne
    const Pending pending = m_pending.session == session ? m_pending : Pending();
    m_pending = {};
    if (!pending.confirm.isEmpty()) {
        static const QStringList yes { u"oui"_s, u"yes"_s, u"ok"_s, u"vas-y"_s, u"confirme"_s };
        static const QStringList no { u"non"_s, u"no"_s, u"annule"_s, u"cancel"_s };
        if (yes.contains(folded)) {
            QStringList answers;
            for (const Intent &intent : pending.confirm)
                answers.append(perform(session, intent, nullptr, true));
            return answers.join(u'\n');
        }
        if (no.contains(folded))
            return m_voice.say(u"cancelled"_s, self);
    }
    if (!pending.choices.isEmpty()) {
        bool number = false;
        const int index = folded.toInt(&number) - 1;
        for (int i = 0; i < pending.choices.size(); ++i) {
            const auto &[id, name] = pending.choices.at(i);
            if (number ? i == index : IntentEngine::fold(name) == folded)
                return perform(session, { pending.choiceKind, id });
        }
    }

    if (!pending.teach.isEmpty()) {
        const auto [answer, handled] = learnFrom(session, pending.teach, text, folded, self);
        if (handled)
            return answer;
    }

    QList<Intent> intents = m_engine.analyze(text);
    if (intents.isEmpty()) {
        static const QStringList greetings { u"bonjour"_s, u"salut"_s, u"coucou"_s, u"bonsoir"_s, u"hello"_s, u"hi"_s };
        if (greetings.contains(folded.section(u' ', 0, 0)))
            intents = { { u"greet"_s, {} } };
        else if (m_actions && LearnedPhrases::acceptable(text))
            return offerToLearn(session, text, self);
        else
            return m_voice.say(u"unknown"_s, self) + u' '
                + tr("Essaie « ouvre le terminal » ou « mets le volume à 30 », ou tape /aide.");
    }

    QStringList answers;
    bool flourished = false;
    // Ce qui agit sur le système, par opposition à la conversation
    const auto acts = [](const Intent &intent) {
        return intent.kind != "greet"_L1 && intent.kind != "thanks"_L1 && !intent.kind.startsWith("talk."_L1)
            && !intent.kind.startsWith("reminder"_L1) && !intent.kind.startsWith("again"_L1)
            && intent.kind != "workspace.prepare"_L1;
    };
    for (qsizetype at = 0; at < intents.size(); ++at) {
        Intent intent = intents.at(at);
        // Une question attend un oui : la suite attend avec elle, pour que
        // « ferme tout et ouvre Steam » n'ouvre pas Steam avant
        if (m_pending.session == session && !m_pending.confirm.isEmpty() && acts(intent)) {
            m_pending.confirm.append(intent);
            continue;
        }
        // La conversation : une phrase, rien à faire sur le système
        if (intent.kind == "greet"_L1 || intent.kind == "thanks"_L1) {
            answers.append(m_voice.say(intent.kind, self));
            continue;
        }
        if (intent.kind == "talk.help"_L1) {
            answers.append(tr("Je peux ouvrir tes applications et tes dossiers, régler le son, la luminosité "
                              "ou le thème, chercher des fichiers, te faire des rappels et retenir ce que tu me confies. Tape /aide pour les commandes."));
            continue;
        }
        if (intent.kind.startsWith("talk."_L1)) {
            answers.append(m_voice.say(intent.kind.mid(5), self));
            continue;
        }

        // « encore », « mets plutôt 40 » : la demande précédente
        // « mets le focus dessus » : l'application de la demande d'avant
        if (intent.value == "@previous"_L1) {
            Intent shared = intent;
            if (m_actions && m_actions->resolve(&shared) && shared.value != "@previous"_L1) {
                intent = shared;
            } else if (m_last.first == session && !m_last.second.value.isEmpty()
                       && (m_last.second.kind.startsWith("app."_L1) || m_last.second.kind.startsWith("spatial."_L1))) {
                intent.value = m_last.second.value;
            } else {
                answers.append(tr("Je ne sais pas à quoi tu fais référence."));
                continue;
            }
        }

        // Nashi Core garde la dernière demande, que la barre ou Airi l'ait faite
        Intent shared = intent;
        if ((intent.kind == "again"_L1 || intent.kind == "again.value"_L1) && m_actions
            && m_actions->resolve(&shared) && shared.kind != intent.kind) {
            intent = shared;
        } else if (intent.kind == "again"_L1 || intent.kind == "again.value"_L1) {
            const QString last = m_last.first == session ? m_last.second.kind.section(u'.', 0, 0) : QString();
            if (intent.kind == "again"_L1 && !last.isEmpty()) {
                intent = m_last.second;
            } else if (last == "volume"_L1 || last == "brightness"_L1) {
                intent = { last, QString::number(qMin(100, intent.value.toInt())) };
            } else {
                answers.append(tr("Je ne sais pas à quoi tu fais référence."));
                continue;
            }
        }
        m_last = { session, intent };

        if (intent.kind.startsWith("reminder"_L1)) {
            answers.append(remind(intent));
            continue;
        }
        // « prépare mon espace de travail » : les applications choisies
        if (intent.kind == "workspace.prepare"_L1) {
            for (const QString &app : m_store.workspaceApps())
                answers.append(perform(session, { u"app.open"_s, app }));
            continue;
        }

        // Redémarrer ou éteindre ne part jamais sans accord, ni fermer
        // une application sur une demande mal tapée
        if (intent.corrected && intent.kind == "app.close"_L1) {
            m_pending.session = session;
            m_pending.confirm.append(intent);
            answers.append(tr("Fermer « %1 » ? (oui / non)").arg(intent.value));
            continue;
        }
        if (intent.kind == "session.reboot"_L1 || intent.kind == "session.poweroff"_L1
            || (intent.corrected && intent.kind.startsWith("session."_L1))) {
            m_pending.session = session;
            m_pending.confirm.append(intent);
            answers.append(intent.kind == "session.reboot"_L1 ? tr("Redémarrer l’ordinateur ? (oui / non)")
                : intent.kind == "session.poweroff"_L1 ? tr("Éteindre l’ordinateur ? (oui / non)")
                : tr("Tu veux bien toucher à la session ? (oui / non)"));
            continue;
        }
        bool failed = false;
        const QString answer = perform(session, intent, &failed);
        // Au plus une petite phrase par réponse
        if (!flourished) {
            const QString extra = m_voice.flourish(failed, self);
            flourished = !extra.isEmpty();
            answers.append(flourished ? extra + u' ' + answer : answer);
        } else {
            answers.append(answer);
        }
        // Une étape manquée : la suite n'a plus de sens
        if (failed) {
            if (at + 1 < intents.size())
                answers.append(tr("Je m’arrête là."));
            break;
        }
    }
    return answers.join(u'\n');
}

QString Assistant::remind(const Intent &intent)
{
    Reminders reminders(m_directory);
    if (intent.kind == "reminder.list"_L1) {
        QList<Reminders::Reminder> list;
        if (!reminders.list(&list))
            return reminders.error();
        if (list.isEmpty())
            return tr("Aucun rappel en attente.");
        QStringList lines { tr("Tes rappels :") };
        for (int i = 0; i < list.size(); ++i)
            lines.append(u"%1. %2 : %3"_s.arg(QString::number(i + 1), moment(list.at(i).when), list.at(i).text));
        return lines.join(u'\n');
    }
    if (intent.kind == "reminder.cancel"_L1) {
        Reminders::Reminder removed;
        if (!reminders.removeAt(intent.value.toInt() - 1, &removed))
            return reminders.error();
        return tr("Rappel annulé : %1").arg(removed.text);
    }
    const Reminders::Reminder reminder = Reminders::parse(intent.value, QDateTime::currentDateTime());
    if (!reminder.when.isValid())
        return tr("Dis-moi quand : « rappelle-moi dans 10 minutes de… » ou « rappelle-moi à 18h de… ».");
    if (reminder.text.isEmpty())
        return tr("Te rappeler quoi ?");
    if (!reminders.add(reminder))
        return reminders.error();
    return tr("C’est noté pour %1 : %2").arg(moment(reminder.when), reminder.text);
}

bool Assistant::command(QJsonObject &session, const QString &text, QString *answer, QString *error)
{
    const QString word = text.section(u' ', 0, 0).toCaseFolded();
    const QString argument = text.section(u' ', 1).trimmed();
    const auto is = [&word](QLatin1StringView french, QLatin1StringView english) {
        return word == french || word == english;
    };
    const auto refuse = [error](const QString &message) {
        *error = message;
        return false;
    };

    if (is("/aide"_L1, "/help"_L1)) {
        *answer = tr("Commandes disponibles :\n"
                     "/retiens texte : enregistrer un souvenir\n"
                     "/souvenirs [page] : consulter les souvenirs, dix par page\n"
                     "/oublie numéro : supprimer un souvenir (ou son texte exact)\n"
                     "/activite texte : définir l’activité de cette conversation\n"
                     "/humeur texte : définir le ton de cette conversation\n"
                     "/familiarite 0.5 : régler la familiarité, entre 0 et 1\n"
                     "/sujet texte : ajouter un sujet récurrent\n"
                     "/moment texte : enregistrer un moment important\n"
                     "/rappels : voir les rappels en attente\n"
                     "/travail applications : choisir celles de l’espace de travail\n"
                     "/aide : afficher cette aide")
            + u"\n\n"_s + tr("Tu peux aussi me le demander : « ouvre le terminal », « mets le volume à 30 », "
                              "« passe en mode sombre », « trouve mes PDF », « ouvre mes téléchargements »…");
        return true;
    }

    if (is("/souvenirs"_L1, "/memories"_L1)) {
        bool number = true;
        const int page = argument.isEmpty() ? 1 : argument.toInt(&number);
        if (!number || page < 1)
            return refuse(tr("Indique un numéro de page positif, par exemple /souvenirs 2."));
        QStringList facts;
        if (!m_store.facts(&facts))
            return refuse(m_store.error());
        if (facts.isEmpty()) {
            *answer = tr("Aucun souvenir enregistré.");
            return true;
        }
        const int pages = (facts.size() + 9) / 10;
        if (page > pages)
            return refuse(tr("Page inexistante. Choisis une page de 1 à %1.").arg(pages));
        QStringList lines { tr("Souvenirs enregistrés (page %1/%2) :").arg(page).arg(pages) };
        for (int i = (page - 1) * 10; i < qMin<qsizetype>(page * 10, facts.size()); ++i)
            lines.append(u"%1. %2"_s.arg(QString::number(i + 1), facts.at(i)));
        *answer = lines.join(u'\n');
        return true;
    }

    if (is("/retiens"_L1, "/remember"_L1)) {
        if (!m_store.addFact(argument))
            return refuse(m_store.error());
        *answer = tr("Souvenir enregistré : %1").arg(argument);
        return true;
    }

    if (is("/oublie"_L1, "/forget"_L1)) {
        if (argument.isEmpty())
            return refuse(tr("Indique le numéro du souvenir (voir /souvenirs) ou son texte exact."));
        QStringList facts;
        if (!m_store.facts(&facts))
            return refuse(m_store.error());
        bool number = false;
        int index = argument.toInt(&number) - 1;
        if (!number)
            index = facts.indexOf(argument);
        if (index < 0 || index >= facts.size())
            return refuse(tr("Ce souvenir n’existe pas."));
        if (!m_store.removeFactAt(index))
            return refuse(m_store.error());
        *answer = tr("Souvenir supprimé : %1").arg(facts.at(index));
        return true;
    }

    if (is("/rappels"_L1, "/reminders"_L1)) {
        *answer = remind({ u"reminder.list"_s, {} });
        return true;
    }

    if (is("/travail"_L1, "/work"_L1)) {
        const QStringList apps = argument.split(u',', Qt::SkipEmptyParts);
        if (apps.isEmpty()) {
            *answer = tr("Ton espace de travail : %1. Pour le changer : /travail editor, terminal")
                .arg(m_store.workspaceApps().join(u", "_s));
            return true;
        }
        if (!m_store.setWorkspaceApps(apps))
            return refuse(m_store.error());
        *answer = tr("Espace de travail enregistré : %1").arg(m_store.workspaceApps().join(u", "_s));
        return true;
    }

    const bool activity = is("/activite"_L1, "/activity"_L1);
    if (activity || is("/humeur"_L1, "/mood"_L1)) {
        const int limit = activity ? 500 : 100;
        if (argument.size() > limit)
            return refuse(tr("Valeur limitée à %1 caractères.").arg(limit));
        session.insert(activity ? u"activity"_s : u"mood"_s, argument);
        *answer = activity ? tr("Activité mise à jour.") : tr("Ton de conversation mis à jour.");
        return true;
    }

    const bool familiarity = is("/familiarite"_L1, "/familiarity"_L1);
    const bool topic = is("/sujet"_L1, "/topic"_L1);
    if (familiarity || topic || word == "/moment"_L1) {
        QJsonObject relationship;
        if (!m_store.readProfile(u"relationship"_s, &relationship))
            return refuse(m_store.error());
        if (familiarity) {
            bool number = false;
            const double value = QString(argument).replace(u',', u'.').toDouble(&number);
            if (!number || !(value >= 0 && value <= 1))
                return refuse(tr("Indique un nombre entre 0 et 1."));
            relationship.insert(u"familiarity"_s, value);
        } else {
            if (argument.isEmpty() || argument.size() > 500)
                return refuse(tr("Indique un texte de 1 à 500 caractères."));
            const QString key = topic ? u"recurring_topics"_s : u"important_moments"_s;
            QJsonArray values = relationship.value(key).toArray();
            if (!values.contains(argument)) {
                if (values.size() >= 50)
                    return refuse(tr("Limite de 50 éléments atteinte."));
                values.append(argument);
            }
            relationship.insert(key, values);
        }
        if (!m_store.writeProfile(u"relationship"_s, relationship))
            return refuse(m_store.error());
        *answer = tr("Relation mise à jour selon ta demande.");
        return true;
    }

    return refuse(tr("Commande inconnue. Tape /aide pour voir les commandes."));
}

QString Assistant::send(const QString &id, const QString &text)
{
    const QString message = text.trimmed();
    if (message.isEmpty() || message.size() > MaxMessageLength) {
        m_error = tr("Le message doit contenir entre 1 et %1 caractères.").arg(MaxMessageLength);
        emit changed();
        return {};
    }

    QJsonObject session = AiriStore::newSession();
    if (!id.isEmpty() && !m_store.readSession(id, &session)) {
        finish(false);
        return {};
    }

    const QString typed = asCommand(message);
    QString answer;
    if (typed.isEmpty()) {
        m_sessionMood = session.value("mood"_L1).toString();
        answer = reply(session.value("id"_L1).toString(), message);
        if (isDefaultTitle(session.value("title"_L1).toString()))
            session.insert(u"title"_s, message.simplified().left(60));
    } else {
        QString refused;
        if (!command(session, typed, &answer, &refused)) {
            m_error = refused;
            emit changed();
            return {};
        }
    }

    const QString kind = typed.isEmpty() ? u"chat"_s : u"command"_s;
    QJsonArray messages = session.value("messages"_L1).toArray();
    for (const auto &[role, content] : { std::pair { u"user"_s, message }, std::pair { u"assistant"_s, answer } }) {
        messages.append(QJsonObject { { u"role"_s, role }, { u"content"_s, content },
            { u"kind"_s, kind }, { u"interrupted"_s, false } });
    }
    int dropped = 0;
    while (messages.size() > MaxSavedMessages) {
        messages.removeFirst();
        ++dropped;
    }
    session.insert(u"messages"_s, messages);
    session.insert(u"summary_upto"_s, qMax(0, session.value("summary_upto"_L1).toInt() - dropped));

    if (!finish(m_store.saveSession(session)))
        return {};
    return session.value("id"_L1).toString();
}

QVariantMap Assistant::ask(const QString &text)
{
    m_opened = false;
    // Conversation supprimée entre-temps : on en commence une autre
    QJsonObject session;
    if (!m_askSession.isEmpty() && !m_store.readSession(m_askSession, &session))
        m_askSession.clear();

    const QString id = send(m_askSession, text);
    if (id.isEmpty())
        return { { u"reply"_s, m_error }, { u"awaiting"_s, false }, { u"opened"_s, false } };
    m_askSession = id;
    return {
        { u"reply"_s, messages(id).last().toMap().value(u"content"_s) },
        { u"awaiting"_s, m_pending.session == id },
        { u"opened"_s, m_opened },
    };
}

bool Assistant::rename(const QString &id, const QString &title)
{
    const QString clean = title.simplified();
    if (clean.isEmpty() || clean.size() > 120) {
        m_error = tr("Le titre doit contenir entre 1 et 120 caractères.");
        emit changed();
        return false;
    }
    QJsonObject session;
    if (!m_store.readSession(id, &session))
        return finish(false);
    session.insert(u"title"_s, clean);
    return finish(m_store.saveSession(session));
}

bool Assistant::remove(const QString &id)
{
    return finish(m_store.deleteSession(id));
}

QStringList Assistant::facts()
{
    QStringList list;
    m_store.facts(&list);
    return list;
}

bool Assistant::addFact(const QString &fact)
{
    return finish(m_store.addFact(fact));
}

bool Assistant::removeFact(int index)
{
    return finish(m_store.removeFactAt(index));
}

bool Assistant::exportTo(const QString &path)
{
    QJsonObject bundle;
    if (!m_store.exportBundle(&bundle))
        return finish(false);
    QSaveFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        // Données personnelles : lisibles par leur seul propriétaire
        file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
        file.write(QJsonDocument(bundle).toJson());
        if (file.commit()) {
            finish(true);
            return true;
        }
    }
    m_error = tr("Sauvegarde impossible : %1").arg(path);
    emit changed();
    return false;
}

bool Assistant::load(const QString &path, QJsonObject *bundle)
{
    if (QFileInfo(path).isDir())
        return m_store.bundleFromFolder(path, bundle);
    QFile file(path);
    if (file.open(QIODevice::ReadOnly))
        *bundle = QJsonDocument::fromJson(file.readAll()).object();
    return true;
}

QVariantMap Assistant::previewImport(const QString &path)
{
    QJsonObject bundle;
    QJsonObject preview;
    if (!load(path, &bundle) || !m_store.previewImport(bundle, &preview))
        return { { u"error"_s, m_store.error() } };
    return preview.toVariantMap();
}

QVariantMap Assistant::importFrom(const QString &path, bool includeProfile)
{
    QJsonObject bundle;
    QJsonObject report;
    const bool ok = load(path, &bundle) && m_store.importBundle(bundle, includeProfile, &report);
    finish(ok);
    return ok ? report.toVariantMap() : QVariantMap { { u"error"_s, m_store.error() } };
}

void Assistant::followLanguage()
{
    m_engine.loadLanguage(QLocale());
    m_voice = Voice();
}
