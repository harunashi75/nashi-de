#include "airiservice.h"
#include "assistant.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

// Note les demandes au lieu d'agir
class FakeActions : public Actions
{
public:
    QStringList done;

    ActionResult run(const Intent &intent) override
    {
        done.append(intent.kind + u':' + intent.value);
        if (intent.kind == "app.open"_L1 && intent.value == "office"_L1)
            return { u"Laquelle ?"_s, { { u"writer"_s, u"Writer"_s }, { u"calc"_s, u"Calc"_s } } };
        return { u"fait"_s };
    }
};

class TestAiri : public QObject
{
    Q_OBJECT

    static void write(const QString &path, const QByteArray &data)
    {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(data);
    }

    static QByteArray read(const QString &path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

    // Disposition d'une ancienne installation d'Airi Mini
    static void oldInstall(const QString &root)
    {
        write(root + u"/data/memory.json"_s, R"({"long_term": ["Aime le thé"]})");
        write(root + u"/data/identity.json"_s, R"({"name": "A.I.R.I.", "extra": 1})");
        write(root + u"/config/personality.json"_s, R"({"tone": ["douce"]})");
        write(root + u"/data/sessions/f5376384-d8d6-44a5-8d48-dcf467af23d6.json"_s,
            R"({"id": "f5376384-d8d6-44a5-8d48-dcf467af23d6", "title": "Éléphant",
                "messages": [{"role": "user", "content": "salut", "kind": "chat", "interrupted": false},
                             {"role": "assistant", "content": "coucou", "kind": "chat", "interrupted": false}],
                "activity": "", "mood": "", "summary": "gardé", "summary_upto": 2,
                "updated_at": "2026-11-01T10:00:00+00:00"})");
    }

private slots:
    void conversationAndMemory()
    {
        QTemporaryDir dir;
        Assistant airi(dir.path());

        const QString id = airi.send({}, u"Bonjour toi"_s);
        QVERIFY(!id.isEmpty());
        QCOMPARE(airi.messages(id).size(), 2);
        QCOMPARE(airi.sessions().first().toMap().value(u"title"_s).toString(), u"Bonjour toi"_s);

        QCOMPARE(airi.send(id, u"/retiens Aime le thé"_s), id);
        QCOMPARE(airi.send(id, u"retiens ceci : Code en C++"_s), id);
        QCOMPARE(airi.facts(), QStringList({ u"Aime le thé"_s, u"Code en C++"_s }));
        QCOMPARE(airi.send(id, u"/oublie 1"_s), id);
        QCOMPARE(airi.facts(), QStringList { u"Code en C++"_s });

        // Refusée : rien n'est enregistré
        const auto before = airi.messages(id).size();
        QVERIFY(airi.send(id, u"/oublie 9"_s).isEmpty());
        QVERIFY(!airi.error().isEmpty());
        QVERIFY(airi.send(id, u"/familiarite nan"_s).isEmpty());
        QVERIFY(airi.send(id, u"/inconnue"_s).isEmpty());
        QCOMPARE(airi.messages(id).size(), before);

        QCOMPARE(airi.sessions(u"BONJOUR"_s).size(), 1);
        QCOMPARE(airi.sessions(u"absent"_s).size(), 0);
        QVERIFY(airi.rename(id, u"  Mon   titre "_s));
        QCOMPARE(airi.sessions().first().toMap().value(u"title"_s).toString(), u"Mon titre"_s);

        // Supprimée avec sa copie de secours
        QVERIFY(airi.remove(id));
        QVERIFY(QDir(dir.path() + u"/sessions"_s).isEmpty());
    }

    void requests()
    {
        QTemporaryDir dir;
        FakeActions actions;
        Assistant airi(dir.path(), &actions);

        const QString id = airi.send({}, u"mets le volume à 30 et passe en mode sombre"_s);
        QCOMPARE(actions.done, QStringList({ u"volume:30"_s, u"theme.dark:"_s }));
        airi.send(id, u"baisse le son"_s);
        airi.send(id, u"mets plutôt 40"_s);
        airi.send(id, u"encore"_s);
        QCOMPARE(actions.done.mid(2), QStringList({ u"volume.down:"_s, u"volume:40"_s, u"volume:40"_s }));
        actions.done.clear();

        // Éteindre attend un « oui » ; autre chose l'abandonne
        airi.send(id, u"éteins l’ordinateur"_s);
        QVERIFY(actions.done.isEmpty());
        airi.send(id, u"non"_s);
        airi.send(id, u"oui"_s);
        QVERIFY(actions.done.isEmpty());
        airi.send(id, u"redémarre"_s);
        airi.send(id, u"oui"_s);
        QCOMPARE(actions.done, QStringList { u"session.reboot:"_s });
        actions.done.clear();
        // Un « oui » ne vaut que dans la conversation qui a demandé
        airi.send(id, u"éteins l’ordinateur"_s);
        airi.send({}, u"oui"_s);
        QVERIFY(actions.done.isEmpty());

        airi.send(id, u"ouvre office"_s);
        airi.send(id, u"2"_s);
        QCOMPARE(actions.done, QStringList({ u"app.open:office"_s, u"app.id:calc"_s }));
        actions.done.clear();

        // Rien n'est fait pour une phrase non comprise ou une commande shell
        airi.send(id, u"sudo rm -rf /"_s);
        QVERIFY(actions.done.isEmpty());
    }

    // Les demandes de la barre : une même conversation, et ce qu'Airi attend
    void askedFromElsewhere()
    {
        QTemporaryDir dir;
        FakeActions actions;
        Assistant airi(dir.path(), &actions);
        AiriService service(&airi);

        QCOMPARE(service.Ask(u"active le bluetooth"_s).value(u"reply"_s).toString(), u"fait"_s);
        QVERIFY(service.Ask(u"éteins l’ordinateur"_s).value(u"awaiting"_s).toBool());
        QVERIFY(!service.Ask(u"oui"_s).value(u"awaiting"_s).toBool());
        QCOMPARE(actions.done.last(), u"session.poweroff:"_s);
        QCOMPARE(airi.sessions().size(), 1);

        QVERIFY(airi.remove(airi.sessions().first().toMap().value(u"id"_s).toString()));
        QCOMPARE(service.Ask(u"active le bluetooth"_s).value(u"reply"_s).toString(), u"fait"_s);
        QCOMPARE(airi.sessions().size(), 1);
    }

    void personality()
    {
        const QJsonObject lively = QJsonDocument::fromJson(
            R"({"traits": {"warmth": 0.9, "playfulness": 0.8, "teasing": 0.7}, "humor": {"enabled": true}})").object();
        const QTime noon(12, 0);
        for (const QString &language : { u"fr"_s, u"en"_s }) {
            Voice voice(language);
            Voice::Character plain;
            Voice::Character airi = Voice::character(lively, {}, {});

            // Chaque situation a une phrase, sobre ou non, sans trou
            for (const QString &situation : { u"greet"_s, u"thanks"_s, u"unknown"_s, u"cancelled"_s, u"how"_s,
                     u"who"_s, u"tired"_s, u"sad"_s, u"happy"_s, u"night"_s, u"bye"_s, u"joke"_s,
                     u"compliment"_s, u"love"_s, u"crisis"_s }) {
                for (const Voice::Character &character : { plain, airi }) {
                    const QStringList phrases = voice.phrases(situation, character, noon);
                    QVERIFY2(!phrases.isEmpty(), qPrintable(language + u' ' + situation));
                    for (const QString &phrase : phrases)
                        QVERIFY2(!phrase.contains(u'{'), qPrintable(phrase));
                }
            }
            // Le caractère élargit le répertoire ; une détresse ne change pas de ton
            QVERIFY(voice.phrases(u"greet"_s, airi, noon).size() > voice.phrases(u"greet"_s, plain, noon).size());
            QCOMPARE(voice.phrases(u"crisis"_s, airi, noon), voice.phrases(u"crisis"_s, plain, noon));
            QVERIFY(voice.phrases(u"crisis"_s, airi, noon).first().contains(u"3114"_s));
            // Jamais deux fois de suite la même
            QString last;
            for (int i = 0; i < 30; ++i) {
                const QString phrase = voice.say(u"greet"_s, airi, noon);
                QVERIFY(phrase != last);
                last = phrase;
            }
            // Sans humour, les actions restent sobres
            QVERIFY(voice.flourish(false, plain).isEmpty());
            airi.sessionMood = u"calme"_s;
            QVERIFY(!Voice::registers(airi, noon).contains(u"playful"_s));
        }
    }

    void talkingDoesNothing()
    {
        QTemporaryDir dir;
        FakeActions actions;
        Assistant airi(dir.path(), &actions);
        const QString id = airi.send({}, u"bonjour, comment ça va ?"_s);
        QCOMPARE(airi.messages(id).last().toMap().value(u"content"_s).toString().count(u'\n'), 1);
        airi.send(id, u"je suis très fatiguée"_s);
        airi.send(id, u"i want to die"_s);
        QVERIFY(airi.messages(id).last().toMap().value(u"content"_s).toString().contains(u"988"_s));
        QVERIFY(actions.done.isEmpty());
    }

    void unreadableFileIsKept()
    {
        QTemporaryDir dir;
        write(dir.path() + u"/memory.json"_s, "pas du JSON");
        Assistant airi(dir.path());
        QVERIFY(!airi.addFact(u"nouveau"_s));
        QCOMPARE(read(dir.path() + u"/memory.json"_s), QByteArray("pas du JSON"));
        QVERIFY(!airi.remove(u"../memory"_s));
        QVERIFY(QFile::exists(dir.path() + u"/memory.json"_s));
    }

    void oldFolderThenExport()
    {
        QTemporaryDir old;
        QTemporaryDir dir;
        oldInstall(old.path());
        Assistant airi(dir.path());
        QVERIFY(airi.addFact(u"Déjà là"_s));

        const QVariantMap preview = airi.previewImport(old.path());
        QCOMPARE(preview.value(u"sessions_new"_s).toInt(), 1);
        QCOMPARE(preview.value(u"facts_new"_s).toInt(), 1);
        QCOMPARE(preview.value(u"profile_files"_s).toInt(), 2);

        // Sans le profil
        QCOMPARE(airi.importFrom(old.path(), false).value(u"sessions_added"_s).toInt(), 1);
        QVERIFY(!QFile::exists(dir.path() + u"/identity.json"_s));
        QCOMPARE(airi.facts(), QStringList({ u"Déjà là"_s, u"Aime le thé"_s }));
        QCOMPARE(airi.sessions(u"elephant"_s).size(), 1);
        // Une seconde fois : rien en double
        QCOMPARE(airi.importFrom(old.path(), true).value(u"sessions_added"_s).toInt(), 0);
        QCOMPARE(airi.facts().size(), 2);
        QCOMPARE(airi.name(), u"A.I.R.I."_s);
        QVERIFY(read(dir.path() + u"/identity.json"_s).contains("extra"));

        // Les champs d'Airi Mini sont conservés
        const QString exported = dir.path() + u"/export.json"_s;
        QVERIFY(airi.exportTo(exported));
        const QJsonObject bundle = QJsonDocument::fromJson(read(exported)).object();
        QCOMPARE(bundle.value("format"_L1).toString(), u"airi-mini-export"_s);
        QCOMPARE(bundle.value("sessions"_L1).toArray().first().toObject().value("summary"_L1).toString(), u"gardé"_s);
        QVERIFY(bundle.value("profile"_L1).toObject().contains("config/personality.json"_L1));

        QTemporaryDir other;
        Assistant fresh(other.path());
        QCOMPARE(fresh.importFrom(exported, true).value(u"profile_files"_s).toInt(), 2);
    }

    void badImportWritesNothing()
    {
        QTemporaryDir dir;
        Assistant airi(dir.path());
        const QString path = dir.path() + u"/bad.json"_s;
        write(path, R"({"format": "airi-mini-export", "version": 1, "memory": ["ok"],
                        "sessions": [{"id": "../../evil", "messages": []}]})");
        QVERIFY(airi.importFrom(path, true).contains(u"error"_s));
        QVERIFY(airi.facts().isEmpty());
        write(path, R"({"format": "airi-mini-export", "version": 1,
                        "profile": {"data/../../evil.json": {}}})");
        QVERIFY(airi.importFrom(path, true).contains(u"error"_s));
    }
};

QTEST_GUILESS_MAIN(TestAiri)
#include "tst_airi.moc"
