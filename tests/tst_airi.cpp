#include "assistant.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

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
