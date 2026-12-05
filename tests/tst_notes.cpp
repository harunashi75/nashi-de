#include "notestore.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

class TestNotes : public QObject
{
    Q_OBJECT

private slots:
    void saveSearchAndRemove()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("data/notes.json"));
        NoteStore store(path);
        QVERIFY(store.notes().isEmpty());

        const QString first = store.save({}, QStringLiteral("Courses"), QStringLiteral("des poires"));
        QVERIFY(!first.isEmpty());
        QTest::qWait(5);
        const QString second = store.save({}, QStringLiteral("Idées"), QString());
        QCOMPARE(store.notes().size(), 2);
        QCOMPARE(store.notes().first().toMap().value(QStringLiteral("id")).toString(), second);
        QCOMPARE(store.notes(QStringLiteral("POIRE")).size(), 1);

        QTest::qWait(5);
        QCOMPARE(store.save(first, QStringLiteral("Marché"), QString()), first);
        QCOMPARE(store.notes().size(), 2);
        QCOMPARE(NoteStore(path).notes().first().toMap().value(QStringLiteral("title")).toString(),
            QStringLiteral("Marché"));

        QVERIFY(store.remove(first));
        QCOMPARE(NoteStore(path).notes().size(), 1);
    }

    void keepsOtherWindowChanges()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("notes.json"));
        NoteStore a(path);
        NoteStore b(path);
        a.save({}, QStringLiteral("a"), QString());
        b.save({}, QStringLiteral("b"), QString());
        QCOMPARE(NoteStore(path).notes().size(), 2);
    }

    void neverOverwritesUnreadableFile()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("notes.json"));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("abîmé");
        file.close();

        NoteStore store(path);
        QVERIFY(!store.error().isEmpty());
        QVERIFY(store.save({}, QStringLiteral("x"), QString()).isEmpty());
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), QByteArray("abîmé"));
    }

    void exportsWithoutOverwriting()
    {
        QTemporaryDir dir;
        NoteStore store(dir.filePath(QStringLiteral("notes.json")));
        const QString path = dir.filePath(QStringLiteral("a.txt"));
        QVERIFY(store.exportText(path, QStringLiteral("Titre"), QStringLiteral("Corps")).isEmpty());
        QVERIFY(!store.exportText(path, QStringLiteral("Autre"), QString()).isEmpty());
        QVERIFY(!store.exportText(QStringLiteral("relatif.txt"), QString(), QString()).isEmpty());
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), QByteArray("Titre\n\nCorps"));
        QVERIFY(store.exportPath(QStringLiteral("a/b")).endsWith(QStringLiteral("a_b.txt")));
    }
};

QTEST_GUILESS_MAIN(TestNotes)
#include "tst_notes.moc"
