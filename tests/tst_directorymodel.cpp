// Lieux ne reconstruit pas sa liste au moindre changement
// (apps/places/directorymodel.cpp), et NList garde sa place (kit/NList.qml)

#include "directorymodel.h"
#include "filethumbnail.h"

#include <QAbstractItemModelTester>
#include <QDir>
#include <QFile>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;

class TestDirectoryModel : public QObject
{
    Q_OBJECT

    static void write(const QString &path, const QByteArray &text = "x")
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(text);
    }

    static QString name(int i) { return u"f%1.txt"_s.arg(i, 2, 10, u'0'); }

    static QStringList names(const DirectoryModel &model)
    {
        QStringList result;
        for (int row = 0; row < model.rowCount(); ++row)
            result.append(model.nameAt(row));
        return result;
    }

private slots:
    void shelf()
    {
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath(u"dossier"_s));
        for (const QString &file : { u"a.txt"_s, u"b.jpg"_s, u"c.jpg"_s, u"d.jpg"_s, u"e.zip"_s })
            write(dir.filePath(file));
        DirectoryModel model;
        QVERIFY(model.openFolder(QUrl::fromLocalFile(dir.path())));
        QTRY_COMPARE(model.count(), 6);

        const QVariantList lines = model.shelf({ { u"pictures"_s, 2 }, { u"documents"_s, 4 }, { u"rest"_s, 2 } });
        QStringList seen;
        for (const QVariant &value : lines) {
            const QVariantMap line = value.toMap();
            QStringList files;
            for (const QVariant &url : line.value(u"urls"_s).toList())
                files.append(url.toUrl().fileName());
            seen.append(line.value(u"band"_s).toString() + (line.value(u"first"_s).toBool() ? u"["_s : u" "_s)
                        + files.join(u',') + (line.value(u"last"_s).toBool() ? u"]"_s : u""_s));
        }
        QCOMPARE(seen, QStringList({ u"folders[dossier]"_s, u"pictures[b.jpg,c.jpg"_s, u"pictures d.jpg]"_s,
                                     u"documents[a.txt]"_s, u"rest[e.zip]"_s }));

        QCOMPARE(model.entryAt(0).value(u"name"_s).toString(), u"dossier"_s);
        QVERIFY(!model.entryAt(99).contains(u"name"_s));
    }

    void shelfByTime()
    {
        QTemporaryDir dir;
        const QDateTime now = QDateTime::currentDateTime();
        const auto put = [&](const QString &file, const QDateTime &time) {
            write(dir.filePath(file));
            QFile written(dir.filePath(file));
            QVERIFY(written.open(QIODevice::ReadWrite));
            QVERIFY(written.setFileTime(time, QFileDevice::FileModificationTime));
        };
        QVERIFY(QDir(dir.path()).mkpath(u"dossier"_s));
        put(u"a.zip"_s, now);
        put(u"b.jpg"_s, now.addDays(-1));
        put(u"c.jpg"_s, now.addYears(-2));
        put(u"d.jpg"_s, now.addYears(-2).addSecs(60));
        put(u"e.txt"_s, now.addYears(-2));
        put(u"f.zip"_s, now.addYears(-3));
        DirectoryModel model;
        QVERIFY(model.openFolder(QUrl::fromLocalFile(dir.path())));
        QTRY_COMPARE(model.count(), 7);

        const QVariantMap columns { { u"pictures"_s, 2 }, { u"documents"_s, 4 }, { u"rest"_s, 2 } };
        const auto drawn = [&](const QList<QUrl> &often) {
            QStringList seen;
            for (const QVariant &value : model.shelf(columns, true, often)) {
                const QVariantMap line = value.toMap();
                QStringList files;
                for (const QVariant &url : line.value(u"urls"_s).toList())
                    files.append(url.toUrl().fileName());
                seen.append((line.value(u"first"_s).toBool() ? line.value(u"title"_s).toString() + u'[' : u" "_s)
                            + files.join(u',') + (line.value(u"last"_s).toBool() ? u"]"_s : u""_s));
            }
            return seen;
        };
        const QUrl often = QUrl::fromLocalFile(dir.filePath(u"f.zip"_s));
        const QString before = QString::number(now.date().year() - 2);
        const QString long_ago = QString::number(now.date().year() - 3);
        const QStringList bySeason { u"aujourd’hui[dossier"_s, u" a.zip]"_s, u"hier[b.jpg]"_s,
                                     before + u"[d.jpg,c.jpg"_s, u" e.txt]"_s };
        // Petit dossier : rien ne remonte
        QCOMPARE(drawn({ often }), bySeason + QStringList { long_ago + u"[f.zip]"_s });

        put(u"g.zip"_s, now.addYears(-3));
        put(u"h.zip"_s, now.addYears(-3));
        QTRY_COMPARE(model.count(), 9);
        // Ce qui sert souvent vient en tête, une seule fois ; l'inconnu est ignoré
        QCOMPARE(drawn({ often, often, QUrl(u"file:///ailleurs"_s) }),
                 QStringList { u"souvent[f.zip]"_s } + bySeason + QStringList { long_ago + u"[g.zip,h.zip]"_s });
        QCOMPARE(drawn({}).first(), bySeason.first());
    }

    // Une vignette déjà connue à la naissance de l'image se voit aussi :
    // c'est ce qui arrive quand on remonte dans un grand dossier
    void knownPreviewShowsAtOnce()
    {
        QTemporaryDir dir;
        QImage red(320, 200, QImage::Format_RGB32);
        red.fill(Qt::red);
        QVERIFY(red.save(dir.filePath(u"a.png"_s)));
        DirectoryModel model;
        QVERIFY(model.openFolder(QUrl::fromLocalFile(dir.path())));
        QTRY_COMPARE(model.count(), 1);
        model.requestPreview(model.urlAt(0));
        if (!QTest::qWaitFor([&] { return !model.previewAt(0).isNull(); }, 10000))
            QSKIP("KIO ne fait pas de vignettes ici");

        QQmlEngine engine;
        qmlRegisterType<FileThumbnail>("Thumbs", 1, 0, "FileThumbnail");
        QQmlComponent component(&engine);
        // Comme dans ShelfView : la rangée est connue avant la vignette
        component.setData("import QtQuick\nimport Thumbs\n"
                          "Item { id: root; required property var directory; readonly property int row: 0\n"
                          "function previewFor(row) { return directory.previewAt(row) }\n"
                          "FileThumbnail { image: root.previewFor(root.row) } }", QUrl());
        const std::unique_ptr<QObject> born(component.createWithInitialProperties(
            { { u"directory"_s, QVariant::fromValue<QObject *>(&model) } }));
        QVERIFY2(born, qPrintable(component.errorString()));
        QVERIFY(born->findChild<FileThumbnail *>()->hasImage());
    }

    void changesOnlyWhatChanged()
    {
        QTemporaryDir dir;
        QStringList expected;
        for (int i = 0; i < 40; ++i) {
            write(dir.filePath(name(i)));
            expected.append(name(i));
        }
        DirectoryModel model;
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        QVERIFY(model.openFolder(QUrl::fromLocalFile(dir.path())));
        QTRY_COMPARE(names(model), expected);
        QSignalSpy resets(&model, &QAbstractItemModel::modelReset);

        for (const int i : { 30, 12, 11 }) {
            QVERIFY(QFile::remove(dir.filePath(name(i))));
            expected.removeOne(name(i));
        }
        QTRY_COMPARE(names(model), expected);

        // Un nouveau nom, donc une autre place
        QVERIFY(QFile::rename(dir.filePath(name(5)), dir.filePath(u"z.txt"_s)));
        expected.removeOne(name(5));
        expected.append(u"z.txt"_s);
        write(dir.filePath(u"a.txt"_s));
        expected.prepend(u"a.txt"_s);
        QTRY_COMPARE(names(model), expected);
        QCOMPARE(resets.count(), 0);
        for (int row = 0; row < model.rowCount(); ++row)
            QCOMPARE(model.rowForUrl(model.urlAt(row)), row);

        // Un autre tri repart de zéro
        model.sortBy(DirectoryModel::Name, true);
        QCOMPARE(resets.count(), 1);
        std::reverse(expected.begin(), expected.end());
        QCOMPARE(names(model), expected);
    }

    void byDateAChangedFileMoves()
    {
        QTemporaryDir dir;
        const QDateTime old = QDateTime::currentDateTime().addDays(-2);
        for (int i = 0; i < 5; ++i) {
            write(dir.filePath(name(i)));
            QFile file(dir.filePath(name(i)));
            QVERIFY(file.open(QIODevice::ReadWrite));
            QVERIFY(file.setFileTime(old.addSecs(i * 60), QFileDevice::FileModificationTime));
        }
        DirectoryModel model;
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        model.sortBy(DirectoryModel::Modified, true);
        QVERIFY(model.openFolder(QUrl::fromLocalFile(dir.path())));
        QTRY_COMPARE(names(model), (QStringList { name(4), name(3), name(2), name(1), name(0) }));
        QSignalSpy resets(&model, &QAbstractItemModel::modelReset);
        write(dir.filePath(name(1)), "plus long");
        write(dir.filePath(u"neuf.txt"_s));
        QTRY_COMPARE(model.rowCount(), 6);
        QTRY_VERIFY(model.rowForUrl(QUrl::fromLocalFile(dir.filePath(name(1)))) < 2);
        QCOMPARE(names(model).last(), name(0));
        QCOMPARE(resets.count(), 0);
    }

    void listKeepsItsPlace_data()
    {
        QTest::addColumn<QByteArray>("header");
        QTest::newRow("sans en-tête") << QByteArray();
        QTest::newRow("avec en-tête") << QByteArray("header: Item { width: 10; height: 200 }");
    }

    void listKeepsItsPlace()
    {
        QFETCH(QByteArray, header);
        QQuickView view;
        QQmlComponent component(view.engine());
        component.setData("import QtQuick\nNList { width: 300; height: 400; property int n: 60; " + header
            + " rows: Array.from({ length: n }, (_, i) => i); delegate: Item { width: 100; height: 40 } }",
            QUrl::fromLocalFile(QStringLiteral(NASHI_KIT_DIR "/Essai.qml")));
        auto *list = qobject_cast<QQuickItem *>(component.create());
        QVERIFY2(list, qPrintable(component.errorString()));
        view.setContent({}, &component, list);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        const auto place = [&] {
            return list->property("contentY").toReal() - list->property("originY").toReal();
        };
        QCOMPARE(place(), 0);

        list->setProperty("contentY", list->property("originY").toReal() + 1000);
        QCOMPARE(place(), 1000);
        list->setProperty("n", 59);
        QCOMPARE(list->property("count").toInt(), 59);
        QCOMPARE(place(), 1000);
        QTest::qWait(100);
        QCOMPARE(place(), 1000);

        // Moins de rangées que la place gardée : la fin, pas du vide
        list->setProperty("n", 20);
        QTest::qWait(100);
        QCOMPARE(place(), 20 * 40 + (header.isEmpty() ? 0 : 200) - 400);

        QVERIFY(QMetaObject::invokeMethod(list, "toTop"));
        QTRY_COMPARE(place(), 0);
    }
};

QTEST_MAIN(TestDirectoryModel)
#include "tst_directorymodel.moc"
