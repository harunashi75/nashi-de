#include "intentengine.h"

#include "foldtext.h"
#include "learnedphrases.h"

#include <QDebug>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QSet>
#include <QFileInfo>
#include <QDir>

using namespace Qt::StringLiterals;

namespace {

// Les demandes que la barre sait afficher (AskBar.qml)
const QSet<QString> BarKinds {
    u"volume"_s, u"brightness"_s, u"accent"_s, u"pdfpage"_s, u"pdfsearch"_s,
    u"extract"_s, u"capture"_s, u"playpause"_s, u"cinema"_s, u"subtitles"_s, u"time"_s,
    u"agenda"_s, u"system"_s, u"wifi"_s, u"undo"_s,
    u"spatial.list"_s, u"space.name"_s, u"note.list"_s, u"note.find"_s, u"photos.recent"_s,
    u"panel.bluetooth"_s, u"panel.appearance"_s, u"panel.accent"_s, u"panel.sound"_s, u"panel.display"_s,
    u"table.sort"_s, u"table.column"_s, u"table.count"_s, u"table.filter"_s, u"table.export"_s,
    u"panel.notifications"_s, u"panel.settings"_s, u"disks"_s, u"torrents"_s,
    u"activity.list"_s, u"activity.new"_s, u"activity.open"_s, u"activity.leave"_s, u"activity.rename"_s,
    u"activity.forget"_s, u"memory.when"_s, u"memory.find"_s, u"memory.forget"_s, u"memory.pause"_s,
    u"memory.resume"_s, u"object.show"_s, u"object.compress"_s, u"object.send"_s, u"object.print"_s,
    u"object.copy"_s, u"object.rename"_s, u"object.move"_s, u"object.reveal"_s, u"object.note"_s,
    u"object.trash"_s, u"object.search"_s, u"control"_s, u"journal.show"_s
};

// Valeur d'une demande qui désigne l'application de la précédente (« dessus »)
const QString PreviousValue = u"@previous"_s;

// Une phrase plus longue n'est pas une commande
constexpr int MaxLength = 200;

}

// Les ressources d'une bibliothèque statique s'inscrivent à la main,
// hors de tout espace de noms
static void initResources()
{
    Q_INIT_RESOURCE(nashi_intents);
}

IntentEngine::IntentEngine(QObject *parent)
    : QObject(parent)
{
    initResources();
    load(u":/nashi/intents/fr.json"_s);
    load(u":/nashi/intents/en.json"_s);

    // Les lexiques : le français et l'anglais, puis la langue de Nashi
    // (QLocale::setDefault, sinon celle du système) si on en a un
    loadLanguage(QLocale(QLocale::French));
    loadLanguage(QLocale(QLocale::English));
    loadLanguage(QLocale());

    connect(&m_learnedWatcher, &QFileSystemWatcher::fileChanged, this, &IntentEngine::reloadLearned);
    connect(&m_learnedWatcher, &QFileSystemWatcher::directoryChanged, this, &IntentEngine::reloadLearned);
}

void IntentEngine::setLearnedFile(const QString &path)
{
    if (!m_learnedWatcher.files().isEmpty())
        m_learnedWatcher.removePaths(m_learnedWatcher.files());
    if (!m_learnedWatcher.directories().isEmpty())
        m_learnedWatcher.removePaths(m_learnedWatcher.directories());
    m_learnedFile = path;
    reloadLearned();
}

void IntentEngine::reloadLearned()
{
    m_learned.clear();
    if (m_learnedFile.isEmpty())
        return;
    for (const LearnedPhrases::Entry &entry : LearnedPhrases(m_learnedFile).list()) {
        // Une action que le moteur ne connaît pas (fichier modifié à la main) est ignorée
        if (m_kinds.contains(entry.kind))
            m_learned.insert(fold(entry.phrase.simplified()), { entry.kind, entry.value, false });
    }
    // Le fichier est remplacé à chaque écriture : le surveiller à nouveau.
    // S'il n'existe pas encore, son dossier prévient de sa création.
    const QString directory = QFileInfo(m_learnedFile).absolutePath();
    if (QFileInfo::exists(m_learnedFile))
        m_learnedWatcher.addPath(m_learnedFile);
    if (QDir().mkpath(directory) && !m_learnedWatcher.directories().contains(directory))
        m_learnedWatcher.addPath(directory);
}

bool IntentEngine::hasLexicon(const QLocale &locale)
{
    initResources();
    for (const QString &name : { locale.name(), QLocale::languageToCode(locale.language()) }) {
        if (QFile::exists(u":/nashi/intents/lexicon/"_s + name + u".json"_s))
            return true;
    }
    return false;
}

void IntentEngine::loadLanguage(const QLocale &locale)
{
    // Le plus précis d'abord : ja_JP, sinon ja
    for (const QString &name : { locale.name(), QLocale::languageToCode(locale.language()) }) {
        const QString path = u":/nashi/intents/lexicon/"_s + name + u".json"_s;
        if (m_lexicons.contains(path))
            return;
        if (QFile::exists(path)) {
            loadLexicon(path);
            return;
        }
    }
}

// Un lexique : { "phrases": { "volume.up": ["monte le son", …], "app.open": ["ouvre {value}"] } }
// {value} : le reste de la phrase ; {number} : un nombre. Une phrase est
// reconnue en entier, sans tenir compte des accents ni de la casse.
void IntentEngine::loadLexicon(const QString &path)
{
    QFile file(path);
    QJsonParseError error;
    const QJsonObject lexicon = file.open(QIODevice::ReadOnly)
        ? QJsonDocument::fromJson(file.readAll(), &error).object() : QJsonObject();
    const QJsonObject phrases = lexicon.value("phrases"_L1).toObject();
    if (phrases.isEmpty()) {
        qWarning() << "Airi : lexique illisible" << path << error.errorString();
        return;
    }
    m_lexicons.insert(path);
    const QJsonObject words = lexicon.value("words"_L1).toObject();
    for (auto entry = words.begin(); entry != words.end(); ++entry) {
        for (const QJsonValue &word : entry.value().toArray())
            m_words[entry.key()].append(word.toString());
    }
    const QJsonObject lists = lexicon.value("lists"_L1).toObject();
    for (auto entry = lists.begin(); entry != lists.end(); ++entry) {
        for (const QJsonValue &text : entry.value().toArray())
            m_lists.insert(Nashi::foldText(text.toString().simplified()), entry.key());
    }
    // Comme les règles de volume et de luminosité des dictionnaires
    static const QHash<QString, std::pair<int, int>> limits {
        { u"volume"_s, { 0, 100 } }, { u"brightness"_s, { 5, 100 } } };

    for (auto entry = phrases.begin(); entry != phrases.end(); ++entry) {
        // « capture:region » : l'action capture, avec la valeur region
        const QString key = entry.key();
        const QString kind = key.section(u':', 0, 0);
        const QString fixed = key.contains(u':') ? key.section(u':', 1) : QString();
        if (kind.isEmpty())
            continue;
        for (const QJsonValue &value : entry.value().toArray()) {
            QString phrase = fold(value.toString().simplified());
            if (phrase.isEmpty() || phrase.size() > MaxLength)
                continue;
            QString pattern = QRegularExpression::escape(phrase);
            pattern.replace(u"\\ "_s, u" "_s).replace(u' ', u"\\s+"_s);
            pattern.replace(u"\\{value\\}"_s, u"(?P<value>.+)"_s)
                   .replace(u"\\{number\\}"_s, u"(?P<value>\\d{1,3}) ?%?"_s);
            // Les mots, pour corriger une faute de frappe (pas pour les écritures
            // sans espaces, où un mot d'une lettre de plus ou de moins change le sens)
            for (const QString &word : phrase.split(u' ', Qt::SkipEmptyParts)) {
                if (word.size() >= 4 && word.at(0).unicode() < 0x2E80 && !word.contains(u'{'))
                    m_vocabulary.append(word);
            }
            m_kinds.insert(kind);
            // Un appel à l'aide se cherche dans toute la phrase, avant le reste
            if (m_urgentKinds.contains(kind) && !phrase.contains(u'{')) {
                Rule rule;
                rule.kind = kind;
                rule.urgent = true;
                rule.pattern = QRegularExpression(u"^(?:.*(?:^|\\W)"_s + pattern + u"(?:\\W|$).*)$"_s,
                    QRegularExpression::UseUnicodePropertiesOption);
                if (rule.pattern.isValid())
                    m_rules.append(rule);
            }
            // Une phrase entière, sans trou : plus précise que n'importe quel motif
            // (« ferme le bluetooth » n'est pas « ferme <une application> »)
            if (!phrase.contains(u'{')) {
                m_exact.insert(phrase, key);
                continue;
            }
            Rule rule;
            rule.kind = kind;
            rule.value = fixed;
            rule.raw = m_rawKinds.contains(kind);
            rule.pattern = QRegularExpression(u"^(?:"_s + pattern + u")$"_s,
                QRegularExpression::UseUnicodePropertiesOption);
            if (!rule.pattern.isValid())
                continue;
            if (limits.contains(rule.kind)) {
                rule.minimum = limits.value(rule.kind).first;
                rule.maximum = limits.value(rule.kind).second;
            }
            rule.fallback = true;
            m_rules.append(rule);
        }
    }
}

QString IntentEngine::listFor(const QString &text) const
{
    return m_lists.value(Nashi::foldText(text.simplified()));
}

QString IntentEngine::fold(const QString &text)
{
    QString result;
    result.reserve(text.size());
    for (const QChar character : text) {
        if (character == u'’') {
            result.append(u'\'');
            continue;
        }
        const QString decomposed = QString(character).normalized(QString::NormalizationForm_D);
        result.append(decomposed.isEmpty() ? character : decomposed.at(0).toLower());
    }
    return result;
}

bool IntentEngine::oneTypoApart(const QString &a, const QString &b)
{
    if (a == b || qAbs(a.size() - b.size()) > 1)
        return false;
    qsizetype start = 0;
    while (start < qMin(a.size(), b.size()) && a.at(start) == b.at(start))
        ++start;
    if (a.size() != b.size()) {
        const QString &longer = a.size() > b.size() ? a : b;
        const QString &shorter = a.size() > b.size() ? b : a;
        return longer.mid(start + 1) == shorter.mid(start);
    }
    if (a.mid(start + 1) == b.mid(start + 1))
        return true;
    // Deux lettres inversées
    return start + 1 < a.size() && a.at(start) == b.at(start + 1) && a.at(start + 1) == b.at(start)
        && a.mid(start + 2) == b.mid(start + 2);
}

void IntentEngine::load(const QString &path)
{
    QFile file(path);
    QJsonParseError error;
    const QJsonObject dictionary = file.open(QIODevice::ReadOnly)
        ? QJsonDocument::fromJson(file.readAll(), &error).object() : QJsonObject();
    if (dictionary.isEmpty()) {
        qWarning() << "Airi : dictionnaire illisible" << path << error.errorString();
        return;
    }

    // {open} dans un motif : tous les synonymes du mot
    const QJsonObject words = dictionary.value("words"_L1).toObject();
    for (auto word = words.begin(); word != words.end(); ++word)
        m_vocabulary += word.value().toString().split(u'|');
    for (const QJsonValue &word : dictionary.value("vocabulary"_L1).toArray())
        m_vocabulary += word.toString();
    const auto expand = [&words](QString pattern) {
        for (auto word = words.begin(); word != words.end(); ++word)
            pattern.replace(u'{' + word.key() + u'}', u"(?:"_s + word.value().toString() + u')');
        return pattern;
    };

    for (const QJsonValue &filler : dictionary.value("fillers"_L1).toArray())
        m_fillers.append(QRegularExpression(filler.toString()));
    for (const QJsonValue &connector : dictionary.value("connectors"_L1).toArray())
        m_connectors.append(connector.toString());

    const QJsonObject maps = dictionary.value("maps"_L1).toObject();
    for (auto map = maps.begin(); map != maps.end(); ++map) {
        const QJsonObject entries = map.value().toObject();
        for (auto entry = entries.begin(); entry != entries.end(); ++entry)
            m_maps[map.key()].insert(entry.key(), entry.value().toString());
    }

    for (const QJsonValue &value : dictionary.value("rules"_L1).toArray()) {
        const QJsonObject object = value.toObject();
        Rule rule;
        rule.kind = object.value("kind"_L1).toString();
        rule.pattern = QRegularExpression(u"^(?:"_s + expand(object.value("pattern"_L1).toString()) + u")$"_s,
            QRegularExpression::UseUnicodePropertiesOption);
        rule.value = object.value("value"_L1).toString();
        rule.map = object.value("map"_L1).toString();
        rule.raw = object.value("raw"_L1).toBool();
        rule.fallback = object.value("fallback"_L1).toBool();
        rule.urgent = object.value("urgent"_L1).toBool();
        rule.minimum = object.value("min"_L1).toInt(-1);
        rule.maximum = object.value("max"_L1).toInt(-1);
        if (!rule.pattern.isValid()) {
            qWarning() << "Airi : motif invalide" << rule.kind << rule.pattern.errorString();
            continue;
        }
        m_kinds.insert(rule.kind);
        if (rule.raw)
            m_rawKinds.insert(rule.kind);
        if (rule.urgent)
            m_urgentKinds.insert(rule.kind);
        m_rules.append(rule);
    }
}

// Politesses et ponctuation finale, sans toucher au reste
QString IntentEngine::strip(const QString &text) const
{
    QString result = text.trimmed();
    for (bool changed = true; changed;) {
        changed = false;
        while (!result.isEmpty() && u".?! ,;。！？、，"_s.contains(result.back())) {
            result.chop(1);
            changed = true;
        }
        const QString folded = fold(result);
        for (const QRegularExpression &filler : m_fillers) {
            const QRegularExpressionMatch found = filler.match(folded);
            if (found.hasMatch() && found.capturedLength() > 0 && found.capturedLength() < result.size()) {
                result = result.remove(found.capturedStart(), found.capturedLength()).trimmed();
                changed = true;
                break;
            }
        }
    }
    return result;
}

bool IntentEngine::match(const QString &text, Intent *intent) const
{
    const QString folded = fold(text);
    // Ce que l'utilisateur lui a appris passe avant tout, puis les phrases
    // entières des lexiques
    const QString whole = fold(text.simplified());
    const auto learned = m_learned.constFind(whole);
    if (learned != m_learned.cend()) {
        *intent = learned.value();
        return true;
    }
    const auto exact = m_exact.constFind(whole);
    if (exact != m_exact.cend()) {
        const QString &key = exact.value();
        *intent = { key.section(u':', 0, 0), key.contains(u':') ? key.section(u':', 1) : QString(), false };
        return true;
    }
    // D'abord les règles précises, dans l'ordre ; puis les attrape-tout,
    // où la plus précise gagne : celle qui reconnaît le plus de texte
    // autour de la valeur (« ouvre les réglages {value} » plutôt que
    // « ouvre {value} »)
    for (const bool fallback : { false, true }) {
        Intent best;
        qsizetype bestLiteral = -1;
        for (const Rule &rule : m_rules) {
            if (rule.fallback != fallback)
                continue;
            const QRegularExpressionMatch found = rule.pattern.match(folded);
            if (!found.hasMatch())
                continue;
            QString value = rule.value;
            qsizetype literal = found.capturedLength();
            const int group = rule.pattern.namedCaptureGroups().indexOf(u"value"_s);
            if (group >= 0 && found.capturedStart(group) >= 0) {
                // Les positions sont les mêmes dans le texte d'origine
                value = (rule.raw ? text : folded)
                    .mid(found.capturedStart(group), found.capturedLength(group)).trimmed();
                literal -= found.capturedLength(group);
            }
            if (!rule.map.isEmpty()) {
                value = m_maps.value(rule.map).value(fold(value));
                if (value.isEmpty())
                    continue;
            }
            if (rule.minimum >= 0)
                value = QString::number(qMax(rule.minimum, value.toInt()));
            if (rule.maximum >= 0)
                value = QString::number(qMin(rule.maximum, value.toInt()));
            // « trouve mes PDFs » : les fichiers s'appellent .pdf
            if (rule.kind == "files.find"_L1) {
                static const QRegularExpression plural(u"^(pdf|png|jpe?g|gif|mp3|mp4|txt|zip|iso|csv|odt|docx?)s$"_s,
                    QRegularExpression::CaseInsensitiveOption);
                if (plural.match(value).hasMatch())
                    value.chop(1);
            }
            if (!fallback) {
                *intent = { rule.kind, value, false };
                return true;
            }
            if (literal > bestLiteral) {
                bestLiteral = literal;
                best = { rule.kind, value, false };
            }
        }
        if (bestLiteral >= 0) {
            *intent = best;
            return true;
        }
    }
    return false;
}

// « ouvre Editor et Terminal » : deux demandes. Le découpage n'est
// retenu que si chaque morceau est compris
QList<Intent> IntentEngine::understand(const QString &text) const
{
    const QRegularExpression separator(u"(?:\\s+(?:"_s + m_connectors.join(u'|') + u")\\s+|\\s*(?!(?<=\\d),\\d),\\s*)"_s);
    const QString folded = fold(text);
    QStringList parts;
    qsizetype start = 0;
    for (auto it = separator.globalMatch(folded); it.hasNext();) {
        const QRegularExpressionMatch found = it.next();
        parts.append(text.mid(start, found.capturedStart() - start));
        start = found.capturedEnd();
    }
    parts.append(text.mid(start));

    // Un rappel garde toute sa phrase : « … de sortir et de fermer »
    Intent first;
    const bool reminder = match(strip(parts.first()), &first) && first.kind == "reminder"_L1;

    if (parts.size() > 1 && !reminder) {
        // Le verbe se reporte : « ouvre Editor et Terminal », « ferme Steam et Discord »
        static const QSet<QString> carried {
            u"app.open"_s, u"app.close"_s, u"spatial.dormant"_s, u"spatial.restore"_s
        };
        QList<Intent> intents;
        for (const QString &part : std::as_const(parts)) {
            const QString clean = strip(part);
            Intent intent;
            if (!match(clean, &intent)) {
                if (intents.isEmpty() || !carried.contains(intents.last().kind) || clean.isEmpty()
                    || clean.count(u' ') > 2)
                    break;
                intent = { intents.last().kind, clean, false };
            }
            // « mets le focus dessus », « arrête ses processus » : l'application
            // de la demande d'avant
            if (intent.value == PreviousValue) {
                QString subject;
                for (auto at = intents.crbegin(); at != intents.crend() && subject.isEmpty(); ++at) {
                    if (at->kind.startsWith(u"app."_s) || at->kind.startsWith(u"spatial."_s))
                        subject = at->value;
                }
                if (subject.isEmpty() || subject == PreviousValue)
                    break;
                intent.value = subject;
            }
            intents.append(intent);
        }
        if (intents.size() == parts.size())
            return intents;
    }

    Intent intent;
    if (match(text, &intent))
        return { intent };
    return {};
}

// Remplace un mot à une faute près d'un mot du dictionnaire, s'il n'y
// a qu'un candidat
QString IntentEngine::correct(const QString &text) const
{
    QStringList words = text.split(u' ', Qt::SkipEmptyParts);
    for (QString &word : words) {
        const QString folded = fold(word);
        if (folded.size() < 4 || m_vocabulary.contains(folded))
            continue;
        QSet<QString> candidates;
        for (const QString &known : m_vocabulary) {
            if (known.size() >= 4 && oneTypoApart(folded, known))
                candidates.insert(known);
        }
        if (candidates.size() == 1)
            word = *candidates.cbegin();
    }
    return words.join(u' ');
}

QList<Intent> IntentEngine::analyze(const QString &text) const
{
    const QString whole = fold(text.simplified().normalized(QString::NormalizationForm_C));
    for (const Rule &rule : m_rules) {
        if (rule.urgent && rule.pattern.match(whole).hasMatch())
            return { { rule.kind, {}, false } };
    }
    if (text.size() > MaxLength)
        return {};
    const QString clean = strip(text.simplified().normalized(QString::NormalizationForm_C));
    QList<Intent> intents = understand(clean);
    if (intents.isEmpty()) {
        const QString corrected = correct(clean);
        if (corrected != clean) {
            intents = understand(strip(corrected));
            for (Intent &intent : intents)
                intent.corrected = true;
        }
    }
    return intents;
}

bool IntentEngine::isCommand(const QString &text)
{
    // Les mots connus seulement : « /home/… » reste une recherche
    static const QRegularExpression command(
        u"^(?:/(?:aide|help|retiens|remember|souvenirs|memories|oublie|forget|activite|activity|humeur|mood"
        "|familiarite|familiarity|sujet|topic|moment|rappels|reminders|travail|work)(?: |$)"
        "|(?:retiens ceci|remember this|oublie ceci|forget this) ?:)"_s,
        QRegularExpression::CaseInsensitiveOption);
    return command.match(text.trimmed()).hasMatch();
}

QVariantList IntentEngine::requests(const QString &text) const
{
    QVariantList result;
    for (const Intent &intent : analyze(text))
        result.append(QVariantMap { { u"kind"_s, intent.kind }, { u"value"_s, intent.value } });
    return result;
}

QVariant IntentEngine::parse(const QString &text) const
{
    if (text.size() <= MaxLength) {
        Intent intent;
        if (match(strip(text.simplified().normalized(QString::NormalizationForm_C)), &intent)
            && BarKinds.contains(intent.kind))
            return QVariantMap { { u"kind"_s, intent.kind }, { u"value"_s, intent.value } };
    }
    return QVariant::fromValue(nullptr);
}
