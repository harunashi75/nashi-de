#include "airistore.h"
#include "foldtext.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>
#include <QUuid>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

const QStringList ProfileNames {
    u"identity"_s, u"mood"_s, u"relationship"_s, u"user_profile"_s, u"heritage_haru"_s, u"personality"_s
};

// Nom du fichier dans un export : le profil était dans data/, la
// personnalité dans config/
QString bundleName(const QString &name)
{
    return (name == "personality"_L1 ? u"config/"_s : u"data/"_s) + name + u".json"_s;
}

bool validId(const QString &id)
{
    const QUuid uuid = QUuid::fromString(id);
    // La forme exacte : l'identifiant devient un nom de fichier
    return !uuid.isNull() && uuid.toString(QUuid::WithoutBraces) == id;
}

// Échanges complets : une demande puis sa réponse
bool validSession(const QJsonObject &session)
{
    if (!validId(session.value("id"_L1).toString()) || !session.value("messages"_L1).isArray())
        return false;
    const QJsonArray messages = session.value("messages"_L1).toArray();
    if (messages.size() % 2)
        return false;
    for (qsizetype i = 0; i < messages.size(); ++i) {
        const QJsonObject message = messages.at(i).toObject();
        if (message.value("role"_L1).toString() != (i % 2 ? "assistant"_L1 : "user"_L1)
            || !message.value("content"_L1).isString())
            return false;
    }
    return true;
}

}

struct AiriStore::Bundle {
    QStringList facts;
    QList<QJsonObject> sessions;
    // nom local -> contenu
    QMap<QString, QJsonObject> profile;
};

AiriStore::AiriStore(const QString &directory)
    : m_directory(directory)
{
}

bool AiriStore::fail(const QString &message)
{
    m_error = message;
    return false;
}

bool AiriStore::readFile(const QString &path, QJsonObject *object)
{
    *object = {};
    QFile file(path);
    if (!file.exists())
        return true;
    if (file.open(QIODevice::ReadOnly)) {
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
        if (document.isObject()) {
            *object = document.object();
            return true;
        }
    }
    return fail(tr("Fichier illisible, conservé intact : %1").arg(path));
}

bool AiriStore::writeFile(const QString &path, const QJsonObject &object)
{
    const QString failed = tr("Sauvegarde impossible : %1").arg(path);
    if (!QDir().mkpath(QFileInfo(path).absolutePath()))
        return fail(failed);

    if (QFile::exists(path)) {
        QJsonObject previous;
        if (!readFile(path, &previous))
            return false;
        QFile source(path);
        QSaveFile backup(path + u".bak"_s);
        if (!source.open(QIODevice::ReadOnly) || !backup.open(QIODevice::WriteOnly))
            return fail(failed);
        backup.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
        backup.write(source.readAll());
        if (!backup.commit())
            return fail(failed);
    }

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return fail(failed);
    file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
    file.write(QJsonDocument(object).toJson());
    return file.commit() || fail(failed);
}

// ----------------------------------------------------------------
// Mémoire et profil
// ----------------------------------------------------------------

bool AiriStore::facts(QStringList *facts)
{
    facts->clear();
    const QString path = m_directory + u"/memory.json"_s;
    QJsonObject memory;
    if (!readFile(path, &memory))
        return false;
    const QJsonValue list = memory.value("long_term"_L1);
    if (!memory.isEmpty() && !list.isArray())
        return fail(tr("Fichier illisible, conservé intact : %1").arg(path));
    for (const QJsonValue &fact : list.toArray()) {
        if (!fact.isString())
            return fail(tr("Fichier illisible, conservé intact : %1").arg(path));
        facts->append(fact.toString());
    }
    return true;
}

bool AiriStore::writeFacts(const QStringList &facts)
{
    return writeFile(m_directory + u"/memory.json"_s,
        { { u"long_term"_s, QJsonArray::fromStringList(facts) } });
}

bool AiriStore::addFact(const QString &fact)
{
    const QString trimmed = fact.trimmed();
    if (trimmed.isEmpty() || trimmed.size() > MaxFactLength)
        return fail(tr("Un souvenir doit contenir entre 1 et 1 000 caractères."));
    QStringList list;
    if (!facts(&list))
        return false;
    if (list.contains(trimmed))
        return true;
    if (list.size() >= MaxFacts)
        return fail(tr("La mémoire est pleine (200 souvenirs). Supprime un souvenir avant d’en ajouter."));
    list.append(trimmed);
    return writeFacts(list);
}

bool AiriStore::removeFactAt(int index)
{
    QStringList list;
    if (!facts(&list))
        return false;
    if (index < 0 || index >= list.size())
        return fail(tr("Ce souvenir n’existe pas."));
    list.removeAt(index);
    return writeFacts(list);
}

QString AiriStore::profilePath(const QString &name) const
{
    return m_directory + u'/' + name + u".json"_s;
}

bool AiriStore::readProfile(const QString &name, QJsonObject *object)
{
    return readFile(profilePath(name), object);
}

bool AiriStore::writeProfile(const QString &name, const QJsonObject &object)
{
    return writeFile(profilePath(name), object);
}

QStringList AiriStore::workspaceApps()
{
    QJsonObject workspace;
    readProfile(u"workspace"_s, &workspace);
    QStringList apps;
    for (const QJsonValue &app : workspace.value("apps"_L1).toArray())
        apps.append(app.toString());
    return apps.isEmpty() ? QStringList { u"editor"_s, u"terminal"_s } : apps;
}

bool AiriStore::setWorkspaceApps(const QStringList &apps)
{
    QStringList clean;
    for (const QString &app : apps) {
        if (!app.trimmed().isEmpty())
            clean.append(app.trimmed());
    }
    if (clean.size() > 8)
        return fail(tr("Huit applications au plus."));
    return writeProfile(u"workspace"_s, { { u"apps"_s, QJsonArray::fromStringList(clean) } });
}

// ----------------------------------------------------------------
// Conversations
// ----------------------------------------------------------------

QString AiriStore::sessionPath(const QString &id) const
{
    return m_directory + u"/sessions/"_s + id + u".json"_s;
}

QJsonObject AiriStore::newSession()
{
    return {
        { u"id"_s, QUuid::createUuid().toString(QUuid::WithoutBraces) },
        { u"title"_s, tr("Nouvelle conversation") },
        { u"messages"_s, QJsonArray() },
        { u"activity"_s, QString() },
        { u"mood"_s, QString() },
        { u"summary"_s, QString() },
        { u"summary_upto"_s, 0 },
    };
}

bool AiriStore::readSession(const QString &id, QJsonObject *session)
{
    if (!validId(id) || !QFile::exists(sessionPath(id)))
        return fail(tr("Conversation introuvable."));
    if (!readFile(sessionPath(id), session))
        return false;
    if (!validSession(*session) || session->value("id"_L1).toString() != id)
        return fail(tr("Fichier illisible, conservé intact : %1").arg(sessionPath(id)));
    return true;
}

bool AiriStore::saveSession(QJsonObject session)
{
    if (!validSession(session))
        return fail(tr("Conversation invalide."));
    session.insert(u"updated_at"_s, QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs));
    return writeFile(sessionPath(session.value("id"_L1).toString()), session);
}

bool AiriStore::deleteSession(const QString &id)
{
    if (!validId(id) || !QFile::exists(sessionPath(id)))
        return fail(tr("Conversation introuvable."));
    // La copie de secours aussi : rien ne doit rester après une suppression
    const QString backup = sessionPath(id) + u".bak"_s;
    if ((QFile::exists(backup) && !QFile::remove(backup)) || !QFile::remove(sessionPath(id)))
        return fail(tr("Suppression impossible : %1").arg(sessionPath(id)));
    return true;
}

QJsonArray AiriStore::sessions(const QString &query)
{
    const QString needle = Nashi::foldText(query.simplified());
    QList<QJsonObject> found;
    const QDir directory(m_directory + u"/sessions"_s);
    const auto names = directory.entryList({ u"*.json"_s }, QDir::Files);
    for (const QString &name : names) {
        const QString id = name.chopped(5);
        QJsonObject session;
        if (!readSession(id, &session)) {
            // Signalée plutôt que cachée
            if (needle.isEmpty() && validId(id))
                found.append({ { u"id"_s, id }, { u"title"_s, tr("⚠ Conversation illisible") } });
            continue;
        }
        bool matches = needle.isEmpty() || Nashi::foldText(session.value("title"_L1).toString()).contains(needle);
        const QJsonArray messages = session.value("messages"_L1).toArray();
        // Ce qu'on montre sous le titre : la phrase qui contient ce qu'on
        // cherche, sinon la dernière que l'utilisateur a écrite
        QString excerpt;
        for (qsizetype i = messages.size() - 1; i >= 0 && excerpt.isEmpty(); --i) {
            const QJsonObject message = messages.at(i).toObject();
            const QString content = message.value("content"_L1).toString();
            if (needle.isEmpty() ? message.value("role"_L1) == "user"_L1 : Nashi::foldText(content).contains(needle)) {
                excerpt = content.simplified().left(200);
                matches = true;
            }
        }
        if (matches) {
            found.append({ { u"id"_s, id }, { u"title"_s, session.value("title"_L1) }, { u"excerpt"_s, excerpt },
                { u"updated_at"_s, session.value("updated_at"_L1) } });
        }
    }
    std::stable_sort(found.begin(), found.end(), [](const QJsonObject &a, const QJsonObject &b) {
        return a.value("updated_at"_L1).toString() > b.value("updated_at"_L1).toString();
    });
    QJsonArray result;
    for (const QJsonObject &session : std::as_const(found))
        result.append(session);
    return result;
}

// ----------------------------------------------------------------
// Export et import
// ----------------------------------------------------------------

bool AiriStore::exportBundle(QJsonObject *bundle)
{
    QStringList list;
    if (!facts(&list))
        return false;

    QJsonObject profile;
    QJsonArray skipped;
    for (const QString &name : ProfileNames) {
        QJsonObject object;
        if (!readProfile(name, &object))
            skipped.append(bundleName(name));
        else if (QFile::exists(profilePath(name)))
            profile.insert(bundleName(name), object);
    }

    QJsonArray exported;
    const QDir directory(m_directory + u"/sessions"_s);
    const auto names = directory.entryList({ u"*.json"_s }, QDir::Files, QDir::Name);
    for (const QString &name : names) {
        QJsonObject session;
        if (readSession(name.chopped(5), &session))
            exported.append(session);
        else
            skipped.append(name);
    }

    *bundle = {
        { u"format"_s, u"airi-mini-export"_s },
        { u"version"_s, 1 },
        { u"exported_at"_s, QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs) },
        { u"memory"_s, QJsonArray::fromStringList(list) },
        { u"profile"_s, profile },
        { u"sessions"_s, exported },
        { u"skipped"_s, skipped },
    };
    return true;
}

bool AiriStore::bundleFromFolder(const QString &folder, QJsonObject *bundle)
{
    const bool isRoot = QFileInfo(folder + u"/data"_s).isDir();
    const QString data = isRoot ? folder + u"/data"_s : folder;
    if (!QFile::exists(data + u"/memory.json"_s) && !QFileInfo(data + u"/sessions"_s).isDir())
        return fail(tr("Ce dossier ne contient pas de données Airi Mini."));

    // Même disposition qu'ici, sauf la personnalité
    AiriStore old(data);
    if (!old.exportBundle(bundle))
        return fail(old.error());
    const QString personality = QDir::cleanPath(data + u"/../config/personality.json"_s);
    if (QFile::exists(personality)) {
        QJsonObject object;
        if (!readFile(personality, &object))
            return false;
        QJsonObject profile = bundle->value("profile"_L1).toObject();
        profile.insert(bundleName(u"personality"_s), object);
        bundle->insert(u"profile"_s, profile);
    }
    return true;
}

// Tout est vérifié avant la première écriture
bool AiriStore::parseBundle(const QJsonObject &json, Bundle *bundle)
{
    if (json.value("format"_L1).toString() != "airi-mini-export"_L1)
        return fail(tr("Ce fichier n’est pas un export Airi."));
    if (json.value("version"_L1).toInt() != 1)
        return fail(tr("Version d’export non prise en charge."));
    const QString invalid = tr("Export invalide : souvenirs, conversations ou profil mal formés.");

    for (const QJsonValue &fact : json.value("memory"_L1).toArray()) {
        if (!fact.isString())
            return fail(invalid);
        if (!bundle->facts.contains(fact.toString()))
            bundle->facts.append(fact.toString());
    }
    for (const QJsonValue &session : json.value("sessions"_L1).toArray()) {
        if (!validSession(session.toObject()))
            return fail(invalid);
        bundle->sessions.append(session.toObject());
    }
    const QJsonObject profile = json.value("profile"_L1).toObject();
    for (auto entry = profile.begin(); entry != profile.end(); ++entry) {
        const auto name = std::find_if(ProfileNames.begin(), ProfileNames.end(),
            [&entry](const QString &candidate) { return bundleName(candidate) == entry.key(); });
        if (name == ProfileNames.end() || !entry.value().isObject())
            return fail(invalid);
        bundle->profile.insert(*name, entry.value().toObject());
    }
    return true;
}

bool AiriStore::previewImport(const QJsonObject &json, QJsonObject *preview)
{
    Bundle bundle;
    QStringList known;
    if (!parseBundle(json, &bundle) || !facts(&known))
        return false;
    const auto existing = std::count_if(bundle.sessions.begin(), bundle.sessions.end(),
        [this](const QJsonObject &session) { return QFile::exists(sessionPath(session.value("id"_L1).toString())); });
    const auto newFacts = std::count_if(bundle.facts.begin(), bundle.facts.end(),
        [&known](const QString &fact) { return !known.contains(fact); });
    *preview = {
        { u"sessions_new"_s, qint64(bundle.sessions.size() - existing) },
        { u"sessions_existing"_s, qint64(existing) },
        { u"facts_new"_s, qint64(newFacts) },
        { u"profile_files"_s, qint64(bundle.profile.size()) },
    };
    return true;
}

bool AiriStore::importBundle(const QJsonObject &json, bool includeProfile, QJsonObject *report)
{
    Bundle bundle;
    QStringList list;
    if (!parseBundle(json, &bundle) || !facts(&list))
        return false;

    int added = 0;
    for (const QJsonObject &session : std::as_const(bundle.sessions)) {
        const QString path = sessionPath(session.value("id"_L1).toString());
        if (QFile::exists(path))
            continue;
        // Tel quel : updated_at reste la date d'origine
        if (!writeFile(path, session))
            return false;
        ++added;
    }

    int factsAdded = 0;
    int overLimit = 0;
    for (const QString &fact : std::as_const(bundle.facts)) {
        if (list.contains(fact))
            continue;
        if (list.size() >= MaxFacts) {
            ++overLimit;
            continue;
        }
        list.append(fact);
        ++factsAdded;
    }
    if (factsAdded && !writeFacts(list))
        return false;

    int replaced = 0;
    if (includeProfile) {
        for (auto entry = bundle.profile.cbegin(); entry != bundle.profile.cend(); ++entry) {
            if (!writeProfile(entry.key(), entry.value()))
                return false;
            ++replaced;
        }
    }

    *report = {
        { u"sessions_added"_s, added },
        { u"facts_added"_s, factsAdded },
        { u"facts_over_limit"_s, overLimit },
        { u"profile_files"_s, replaced },
    };
    return true;
}
