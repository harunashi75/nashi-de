#include "learnedphrases.h"

#include "intentengine.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

using namespace Qt::StringLiterals;

namespace {

struct Known {
    const char *kind;
    const char *value;
    const char *label;
};

// Les noms sont traduits avec le reste de l'interface (catalogues .ts)
const Known KnownActions[] = {
    { "volume.up", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Monter le volume") },
    { "volume.down", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Baisser le volume") },
    { "mute.on", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Couper le son") },
    { "mute.off", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Remettre le son") },
    { "brightness.up", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Augmenter la luminosité") },
    { "brightness.down", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Baisser la luminosité") },
    { "wifi.on", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Activer le Wi-Fi") },
    { "wifi.off", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Couper le Wi-Fi") },
    { "bluetooth.on", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Activer le Bluetooth") },
    { "bluetooth.off", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Couper le Bluetooth") },
    { "theme.dark", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Thème sombre") },
    { "theme.light", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Thème clair") },
    { "dnd.on", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Ne pas déranger : activer") },
    { "dnd.off", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Ne pas déranger : arrêter") },
    { "nightlight.on", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Veilleuse : activer") },
    { "nightlight.off", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Veilleuse : arrêter") },
    { "mic.on", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Réactiver le micro") },
    { "mic.off", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Couper le micro") },
    { "session.lock", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Verrouiller la session") },
    { "session.suspend", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Mettre en veille") },
    { "playpause", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Lecture ou pause") },
    { "media.next", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Piste suivante") },
    { "media.previous", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Piste précédente") },
    { "panel.settings", "", QT_TRANSLATE_NOOP("LearnedPhrases", "Ouvrir les Réglages") },
};

QString key(const QString &phrase)
{
    return IntentEngine::fold(phrase.simplified());
}

}

QList<LearnedPhrases::Choice> LearnedPhrases::choices()
{
    QList<Choice> result;
    for (const Known &known : KnownActions) {
        result.append({ QString::fromLatin1(known.kind), QString::fromLatin1(known.value),
                        QCoreApplication::translate("LearnedPhrases", known.label) });
    }
    return result;
}

QString LearnedPhrases::label(const QString &kind, const QString &value)
{
    for (const Known &known : KnownActions) {
        if (kind == QLatin1String(known.kind) && value == QLatin1String(known.value))
            return QCoreApplication::translate("LearnedPhrases", known.label);
    }
    return {};
}

bool LearnedPhrases::acceptable(const QString &phrase)
{
    const QString clean = phrase.simplified();
    return !clean.isEmpty() && clean.size() <= MaxPhraseLength && !IntentEngine::isCommand(clean);
}

QList<LearnedPhrases::Entry> LearnedPhrases::list()
{
    m_error.clear();
    QFile file(m_path);
    if (!file.exists())
        return {};
    if (!file.open(QIODevice::ReadOnly)) {
        m_error = QCoreApplication::translate("LearnedPhrases", "Impossible de lire ce qu’Airi a appris.");
        return {};
    }
    QJsonParseError parse;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parse);
    if (parse.error != QJsonParseError::NoError || !document.isArray()) {
        m_error = QCoreApplication::translate("LearnedPhrases", "Le fichier de ce qu’Airi a appris est illisible.");
        return {};
    }
    QList<Entry> entries;
    for (const QJsonValue &value : document.array()) {
        const QJsonObject object = value.toObject();
        const Entry entry { object.value("phrase"_L1).toString(), object.value("kind"_L1).toString(),
                            object.value("value"_L1).toString() };
        if (acceptable(entry.phrase) && !entry.kind.isEmpty() && entries.size() < MaxEntries)
            entries.append(entry);
    }
    return entries;
}

bool LearnedPhrases::write(const QList<Entry> &entries)
{
    QJsonArray array;
    for (const Entry &entry : entries) {
        array.append(QJsonObject { { "phrase"_L1, entry.phrase }, { "kind"_L1, entry.kind },
                                   { "value"_L1, entry.value } });
    }
    QDir().mkpath(QFileInfo(m_path).absolutePath());
    QSaveFile file(m_path);
    if (!file.open(QIODevice::WriteOnly) || file.write(QJsonDocument(array).toJson()) < 0 || !file.commit()) {
        m_error = QCoreApplication::translate("LearnedPhrases", "Impossible d’enregistrer ce qu’Airi a appris.");
        return false;
    }
    return true;
}

bool LearnedPhrases::add(const Entry &entry)
{
    if (!acceptable(entry.phrase) || entry.kind.isEmpty())
        return false;
    // Un fichier illisible n'est pas écrasé
    QList<Entry> entries = list();
    if (!m_error.isEmpty())
        return false;
    const QString wanted = key(entry.phrase);
    entries.removeIf([&](const Entry &known) { return key(known.phrase) == wanted; });
    if (entries.size() >= MaxEntries)
        entries.removeFirst();
    entries.append({ entry.phrase.simplified(), entry.kind, entry.value });
    return write(entries);
}

bool LearnedPhrases::remove(const QString &phrase)
{
    QList<Entry> entries = list();
    if (!m_error.isEmpty())
        return false;
    const QString wanted = key(phrase);
    const qsizetype before = entries.size();
    entries.removeIf([&](const Entry &known) { return key(known.phrase) == wanted; });
    return entries.size() == before || write(entries);
}
