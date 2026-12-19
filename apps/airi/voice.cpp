#include "voice.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocale>
#include <QRandomGenerator>

using namespace Qt::StringLiterals;

// Les ressources d'une bibliothèque statique s'inscrivent à la main,
// hors de tout espace de noms
static void initVoiceResources()
{
    Q_INIT_RESOURCE(nashi_voice);
}

Voice::Voice(const QString &language)
{
    initVoiceResources();
    // La langue demandée, sinon celle de Nashi (« pt_BR », sinon « pt ») ;
    // l'anglais quand elle n'a pas encore de voix
    const QLocale locale = language.isEmpty() ? QLocale() : QLocale(language);
    for (const QString &name : { locale.name(), QLocale::languageToCode(locale.language()), u"en"_s }) {
        QFile file(u":/nashi/voice/"_s + name + u".json"_s);
        if (file.open(QIODevice::ReadOnly)) {
            m_phrases = QJsonDocument::fromJson(file.readAll()).object();
            m_language = name.section(u'_', 0, 0);
            break;
        }
    }
    // Une voix pas finie : ce qui lui manque se dit en anglais
    if (m_language != "en"_L1) {
        QFile english(u":/nashi/voice/en.json"_s);
        if (english.open(QIODevice::ReadOnly)) {
            const QJsonObject fallback = QJsonDocument::fromJson(english.readAll()).object();
            for (auto situation = fallback.begin(); situation != fallback.end(); ++situation) {
                if (!m_phrases.contains(situation.key()))
                    m_phrases.insert(situation.key(), situation.value());
            }
        }
    }
}

Voice::Character Voice::character(const QJsonObject &personality, const QJsonObject &mood,
    const QJsonObject &relationship)
{
    Character result;
    const QJsonObject traits = personality.value("traits"_L1).toObject();
    result.warmth = traits.value("warmth"_L1).toDouble();
    result.playfulness = traits.value("playfulness"_L1).toDouble();
    result.teasing = traits.value("teasing"_L1).toDouble();
    result.humor = personality.value("humor"_L1).toObject().value("enabled"_L1).toBool();
    result.energy = mood.value("energy"_L1).toDouble(0.5);
    result.familiarity = relationship.value("familiarity"_L1).toDouble();
    for (const QJsonValue &topic : relationship.value("recurring_topics"_L1).toArray()) {
        // Un long texte ne tient pas dans une phrase
        if (!topic.toString().isEmpty() && topic.toString().size() <= 40)
            result.topics.append(topic.toString());
    }
    return result;
}

QStringList Voice::registers(const Character &character, const QTime &time)
{
    QStringList result { u"base"_s };
    const QString mood = character.sessionMood.toCaseFolded();
    const bool askedCalm = mood.contains(u"calm"_s) || mood.contains(u"doux"_s) || mood.contains(u"douce"_s);
    const bool askedLively = mood.contains(u"énerg"_s) || mood.contains(u"joy"_s) || mood.contains(u"lively"_s);

    if (character.warmth >= 0.6)
        result.append(u"warm"_s);
    if (character.humor && character.playfulness >= 0.5 && !askedCalm)
        result.append(u"playful"_s);
    if (character.humor && character.teasing >= 0.5 && !askedCalm)
        result.append(u"teasing"_s);
    if (askedCalm || (!askedLively && character.energy < 0.4))
        result.append(u"calm"_s);
    else if (askedLively || character.energy > 0.75)
        result.append(u"lively"_s);
    if (character.familiarity >= 0.5)
        result.append(u"close"_s);
    result.append(time.hour() < 5 || time.hour() >= 23 ? u"night"_s
        : time.hour() < 12 ? u"morning"_s : time.hour() >= 18 ? u"evening"_s : u"day"_s);
    return result;
}

QStringList Voice::phrases(const QString &situation, const Character &character, const QTime &time) const
{
    const QJsonObject byRegister = m_phrases.value(situation).toObject();
    QStringList result;
    for (const QString &name : registers(character, time)) {
        for (const QJsonValue &value : byRegister.value(name).toArray()) {
            QString phrase = value.toString();
            // {topic} : seulement s'il y a un sujet à évoquer
            if (phrase.contains(u"{topic}"_s)) {
                if (character.topics.isEmpty())
                    continue;
                phrase.replace(u"{topic}"_s,
                    character.topics.at(QRandomGenerator::global()->bounded(character.topics.size())));
            }
            // Sans prénom connu, la phrase se passe de lui
            if (character.user.isEmpty()) {
                phrase.remove(u", {user}"_s);
                phrase.remove(u" {user}"_s);
                phrase.remove(u"{user}, "_s);
            }
            phrase.replace(u"{user}"_s, character.user);
            phrase.replace(u"{name}"_s, character.name);
            result.append(phrase);
        }
    }
    return result;
}

QString Voice::say(const QString &situation, const Character &character, const QTime &time)
{
    QStringList choices = phrases(situation, character, time);
    if (choices.size() > 1)
        choices.removeAll(m_last.value(situation));
    if (choices.isEmpty())
        return {};
    const QString phrase = choices.at(QRandomGenerator::global()->bounded(choices.size()));
    m_last.insert(situation, phrase);
    return phrase;
}

QString Voice::flourish(bool failed, const Character &character)
{
    // Sobre sans humour, et pas à chaque fois : cela deviendrait lassant
    if (!character.humor || character.playfulness < 0.5 || QRandomGenerator::global()->bounded(2))
        return {};
    return say(failed ? u"failed"_s : u"done"_s, character);
}
