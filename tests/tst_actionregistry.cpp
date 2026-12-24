// Le registre des actions (src/core/actionregistry.cpp) contre tout ce qui en
// nomme une : le code, l'interface, les règles et les lexiques d'Airi. Une
// faute de frappe ou un oubli ne se voit pas à la compilation ; il se voit ici.

#include "actionregistry.h"

#include <QDirIterator>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace Core;

namespace {

QByteArray read(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

const QString Root = QStringLiteral(NASHI_SOURCE_DIR "/");

}

class TestActionRegistry : public QObject
{
    Q_OBJECT

    // « volume. » : au moins une demande connue commence ainsi
    static bool matchesSome(const QString &prefix)
    {
        for (const ActionRegistry::Action &action : ActionRegistry::all()) {
            if (action.kind.startsWith(prefix))
                return true;
        }
        return false;
    }

    static bool accepts(const QString &kind)
    {
        // Les contrôles des applications, déclarés par elles
        if (kind.startsWith("appcontrol."_L1))
            return true;
        return kind.endsWith(u'.') ? matchesSome(kind) : ActionRegistry::known(kind);
    }

private slots:
    void eachActionOnce()
    {
        QSet<QString> seen;
        for (const ActionRegistry::Action &action : ActionRegistry::all()) {
            QVERIFY2(!seen.contains(action.kind), qPrintable(action.kind));
            seen.insert(action.kind);
            QVERIFY2(!action.kind.isEmpty() && !action.kind.endsWith(u'.'), qPrintable(action.kind));
            // La phrase a une place pour la valeur, ou n'en attend pas
            const bool hole = action.text && QByteArray(action.text).contains("%1");
            QVERIFY2(hole == (action.value != ActionRegistry::Value::None), qPrintable(action.kind));
        }
        QVERIFY(seen.size() > 150);
        QVERIFY(ActionRegistry::known(u"store.install.id"_s));
        QVERIFY(!ActionRegistry::known(u"store.instal"_s));
    }

    // Toute chaîne du code qui a la forme d'une action (« store.install »,
    // « volume. ») et sa première partie
    void codeNamesKnownActions()
    {
        QSet<QString> families;
        for (const ActionRegistry::Action &action : ActionRegistry::all()) {
            if (action.kind.contains(u'.'))
                families.insert(action.kind.section(u'.', 0, 0));
        }
        static const QRegularExpression dotted(u"\"([a-z]+(?:\\.[a-z]+)*\\.?)\""_s);
        static const QRegularExpression declared(u"(?:kinds|sensitive|sensitiveWhenCorrected) = \\{([^}]*)\\}"_s);
        static const QRegularExpression literal(u"u\"([^\"]+)\"_s"_s);
        static const QRegularExpression compared(u"intent\\.kind [!=]= \"([^\"]+)\""_s);

        QStringList unknown;
        int found = 0;
        const auto check = [&](const QString &kind, const QString &path) {
            ++found;
            if (!accepts(kind))
                unknown.append(kind + u" ("_s + path.mid(Root.size()) + u')');
        };
        for (const QString &folder : { u"src"_s, u"apps/airi"_s, u"ui"_s }) {
            QDirIterator files(Root + folder, { u"*.cpp"_s, u"*.h"_s, u"*.qml"_s }, QDir::Files,
                               QDirIterator::Subdirectories);
            while (files.hasNext()) {
                const QString path = files.next();
                if (path.contains("actionregistry"_L1))
                    continue;
                const QString text = QString::fromUtf8(read(path));
                for (const auto &match : dotted.globalMatch(text)) {
                    const QString kind = match.captured(1);
                    // « #include "memory.h" »
                    if (kind.contains(u'.') && !kind.endsWith(".h"_L1) && families.contains(kind.section(u'.', 0, 0)))
                        check(kind, path);
                }
                for (const auto &match : declared.globalMatch(text)) {
                    for (const auto &kind : literal.globalMatch(match.captured(1)))
                        check(kind.captured(1), path);
                }
                for (const auto &match : compared.globalMatch(text))
                    check(match.captured(1), path);
            }
        }
        QVERIFY(found > 300);
        QVERIFY2(unknown.isEmpty(), qPrintable(unknown.join(u", "_s)));
    }

    void rulesAndLexiconsNameKnownActions()
    {
        const QString folder = Root + u"apps/airi/intents/"_s;
        QStringList unknown;
        for (const QString &language : { u"fr"_s, u"en"_s }) {
            const QJsonArray rules = QJsonDocument::fromJson(read(folder + language + u".json"_s))
                                         .object().value("rules"_L1).toArray();
            QVERIFY(rules.size() > 50);
            for (const QJsonValue &rule : rules) {
                const QString kind = rule.toObject().value("kind"_L1).toString();
                if (!accepts(kind))
                    unknown.append(language + u" : "_s + kind);
            }
            // « object.send: » : la même action, avec une valeur fixée
            const QStringList phrases = QJsonDocument::fromJson(read(folder + u"lexicon/"_s + language + u".json"_s))
                                            .object().value("phrases"_L1).toObject().keys();
            QVERIFY(phrases.size() > 100);
            for (const QString &key : phrases) {
                if (!accepts(key.section(u':', 0, 0)))
                    unknown.append(u"lexique "_s + language + u" : "_s + key);
            }
        }
        QVERIFY2(unknown.isEmpty(), qPrintable(unknown.join(u", "_s)));
    }
};

QTEST_GUILESS_MAIN(TestActionRegistry)
#include "tst_actionregistry.moc"
