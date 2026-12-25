// Ce que Lieux calcule sans interface (apps/places/placelogic.cpp)

#include "placelogic.h"
#include "placewords.h"

#include <QTest>

using namespace Qt::StringLiterals;

class TestPlaceLogic : public QObject
{
    Q_OBJECT

    static QVariantMap place(const QString &name, const QString &path)
    {
        return { { u"name"_s, name }, { u"url"_s, QUrl::fromLocalFile(path) } };
    }

    static QStringList names(const QVariantList &steps)
    {
        QStringList result;
        for (const QVariant &step : steps)
            result.append(step.toMap().value(u"name"_s).toString() + u'=' + step.toMap().value(u"url"_s).toUrl().toLocalFile());
        return result;
    }

    static QList<int> rows(const QVariantMap &picked)
    {
        QList<int> result;
        for (const QVariant &row : picked.value(u"rows"_s).toList())
            result.append(row.toInt());
        return result;
    }

private slots:
    // Un fichier arrive ou part : la sélection reste sur les mêmes choses
    void selectionFollowsItsRows()
    {
        const QList<int> rows { 1, 4, 5, 9 };
        QCOMPARE(PlaceLogic::shifted(rows, 4, 2), (QList<int> { 1, 6, 7, 11 }));
        QCOMPARE(PlaceLogic::shifted(rows, 4, -1), (QList<int> { 1, 4, 8 }));
        QCOMPARE(PlaceLogic::shifted(rows, 0, -10), QList<int>());
        QCOMPARE(PlaceLogic::shifted(rows, 10, -3), rows);
    }

    // Un document au format zip s'ouvre, il ne se parcourt pas
    void documentsAreNotArchives()
    {
        for (const auto &name : { u"a.ods"_s, u"a.odt"_s, u"a.docx"_s, u"a.xlsx"_s, u"a.epub"_s, u"a.jar"_s })
            QVERIFY2(!PlaceWords::isArchive(name), qPrintable(name));
        for (const auto &name : { u"a.zip"_s, u"a.7z"_s, u"a.tar.gz"_s, u"a.tar.xz"_s, u"a.rar"_s })
            QVERIFY2(PlaceWords::isArchive(name), qPrintable(name));
    }

    void addresses()
    {
        const QUrl photos = QUrl::fromLocalFile(u"/home/demo/Mes photos #1/"_s);
        QCOMPARE(PlaceLogic::nameOf(photos), u"Mes photos #1"_s);
        QCOMPARE(PlaceLogic::parentOf(photos), QUrl::fromLocalFile(u"/home/demo"_s));
        QCOMPARE(PlaceLogic::parentOf(QUrl::fromLocalFile(u"/home"_s)), QUrl::fromLocalFile(u"/"_s));
        QCOMPARE(PlaceLogic::parentOf(QUrl::fromLocalFile(u"/"_s)), QUrl::fromLocalFile(u"/"_s));
        QCOMPARE(PlaceLogic::parentOf(QUrl(u"smb://nas/share/films"_s)), QUrl(u"smb://nas/share"_s));
        QCOMPARE(PlaceLogic::pathOf(PlaceLogic::fileUrl(u"/tmp/été #2"_s)), u"/tmp/été #2"_s);
    }

    void places()
    {
        const QVariantList all { place(u"Racine"_s, u"/"_s), place(u"Dossier personnel"_s, u"/home/demo"_s),
                                 place(u"Documents"_s, u"/home/demo/Documents"_s),
                                 place(u"Clé"_s, u"/run/media/demo/KEY"_s), { QVariantMap { { u"name"_s, u"Réseau"_s },
                                                                                         { u"url"_s, QUrl(u"smb://nas"_s) } } } };
        // Le plus proche l'emporte ; « Documents2 » n'est pas dans « Documents »
        QCOMPARE(PlaceLogic::placeFor(QUrl::fromLocalFile(u"/home/demo/Documents/Thèse"_s), all).value(u"name"_s).toString(), u"Documents"_s);
        QCOMPARE(PlaceLogic::placeFor(QUrl::fromLocalFile(u"/home/demo/Documents2"_s), all).value(u"name"_s).toString(), u"Dossier personnel"_s);
        QVERIFY(PlaceLogic::placeFor(QUrl::fromLocalFile(u"/home/demo/Documents/"_s), all).value(u"atRoot"_s).toBool());
        QVERIFY(!PlaceLogic::placeFor(QUrl::fromLocalFile(u"/home/demo/Documents/a"_s), all).value(u"atRoot"_s).toBool());
        QCOMPARE(PlaceLogic::placeFor(QUrl::fromLocalFile(u"/etc"_s), all).value(u"name"_s).toString(), u"Racine"_s);
        QVERIFY(PlaceLogic::placeFor(QUrl(u"smb://nas/x"_s), all).isEmpty());

        QCOMPARE(names(PlaceLogic::trail(QUrl::fromLocalFile(u"/home/demo/Documents/Thèse/chapitre 1"_s), all)),
                 QStringList({ u"Documents=/home/demo/Documents"_s, u"Thèse=/home/demo/Documents/Thèse"_s,
                               u"chapitre 1=/home/demo/Documents/Thèse/chapitre 1"_s }));
        QCOMPARE(names(PlaceLogic::trail(QUrl::fromLocalFile(u"/etc/xdg"_s), all)),
                 QStringList({ u"Racine=/"_s, u"etc=/etc"_s, u"xdg=/etc/xdg"_s }));
        // Sans lieu connu, le fil part de la racine
        QCOMPARE(names(PlaceLogic::trail(QUrl::fromLocalFile(u"/srv/a"_s), {})),
                 QStringList({ u"srv=/srv"_s, u"a=/srv/a"_s }));
    }

    void filters()
    {
        QVERIFY(PlaceLogic::matches(u"Été 2026"_s, u"ete"_s));
        QVERIFY(PlaceLogic::matches(u"thèse.pdf"_s, u"THESE"_s));
        QVERIFY(PlaceLogic::matches(u"x"_s, QString()));
        QVERIFY(!PlaceLogic::matches(u"budget"_s, u"photos"_s));
    }

    void drives()
    {
        const QVariantMap volumeA { { u"mounted"_s, true }, { u"total"_s, 100.0 }, { u"used"_s, 40.0 },
                                    { u"hasFilesystem"_s, true }, { u"usage"_s, u"filesystem"_s } };
        const QVariantMap volumeB { { u"mounted"_s, false }, { u"total"_s, 50.0 }, { u"used"_s, 0.0 },
                                    { u"hasFilesystem"_s, true }, { u"hidden"_s, true }, { u"usage"_s, u"filesystem"_s } };
        const QVariantMap swap { { u"hasFilesystem"_s, false }, { u"usage"_s, u"other"_s } };
        QCOMPARE(PlaceLogic::driveFree({ { u"volumes"_s, QVariantList { volumeA, volumeB, swap } } }), 60.0);
        QCOMPARE(PlaceLogic::driveFree({ { u"volumes"_s, QVariantList { volumeB } } }), -1.0);
        QCOMPARE(PlaceLogic::driveFree({}), -1.0);
        QCOMPARE(PlaceLogic::openableVolumes({ { u"volumes"_s, QVariantList { volumeA, volumeB, swap } } }),
                 QVariantList { volumeA });
    }

    void visits()
    {
        const QByteArray memory = R"({"entries":[
            {"kind":"folder","target":"/a/japon"},
            {"kind":"folder","target":"/a/japon/kyoto/gion"},
            {"kind":"file","target":"/a/japon/plan.pdf"},
            {"kind":"file","target":"/a/japonais.txt"},
            {"kind":"app","target":"/a/photos"},
            {"kind":"folder","target":"/a/photos"}]})";
        QCOMPARE(PlaceLogic::visits(memory, { u"/a/japon"_s, u"/a/photos"_s, u"/a/vide"_s }), QList<int>({ 3, 1, 0 }));
        // Mémoire absente, vidée ou illisible : personne n'est plus grand
        QCOMPARE(PlaceLogic::visits({}, { u"/a/japon"_s }), QList<int>({ 0 }));
        QCOMPARE(PlaceLogic::visits("{oups", { u"/a/japon"_s }), QList<int>({ 0 }));
    }

    void often()
    {
        const QDateTime now(QDate(2026, 6, 20), QTime(12, 0));
        const QByteArray memory = R"({"entries":[
            {"kind":"file","target":"/a/vieux.pdf","last":"2026-04-10T10:00:00"},
            {"kind":"file","target":"/a/vieux.pdf","last":"2026-04-11T10:00:00"},
            {"kind":"file","target":"/a/vieux.pdf","last":"2026-04-12T10:00:00"},
            {"kind":"folder","target":"/a/japon","last":"2026-06-19T10:00:00"},
            {"kind":"file","target":"/a/japon/kyoto/plan.pdf","last":"2026-06-18T10:00:00"},
            {"kind":"file","target":"/a/une-fois.txt","last":"2026-06-20T10:00:00"},
            {"kind":"folder","target":"/a","last":"2026-06-20T10:00:00"},
            {"kind":"folder","target":"/abc/x","last":"2026-06-20T10:00:00"},
            {"kind":"folder","target":"/abc/x","last":"2026-06-20T11:00:00"},
            {"kind":"app","target":"/a/app","last":"2026-06-20T10:00:00"},
            {"kind":"app","target":"/a/app","last":"2026-06-20T11:00:00"}]})";
        // Récent d'abord, même moins souvent ; une seule fois n'est pas souvent
        QCOMPARE(PlaceLogic::often(memory, u"/a"_s, now), QStringList({ u"/a/japon"_s, u"/a/vieux.pdf"_s }));
        QCOMPARE(PlaceLogic::often(memory, u"/"_s, now).size(), 2);
        QVERIFY(PlaceLogic::often({}, u"/a"_s, now).isEmpty());
    }

    void moments()
    {
        const QDateTime now(QDate(2026, 6, 20), QTime(12, 0));
        const auto moment = [&](int year, int month, int day) {
            return PlaceWords::moment(QDateTime(QDate(year, month, day), QTime(23, 0)), now);
        };
        QCOMPARE(moment(2026, 6, 20), u"aujourd’hui"_s);
        QCOMPARE(moment(2027, 1, 1), u"aujourd’hui"_s);
        QCOMPARE(moment(2026, 6, 19), u"hier"_s);
        QCOMPARE(moment(2026, 6, 14), u"cette semaine"_s);
        QCOMPARE(moment(2026, 6, 13), u"ce mois-ci"_s);
        QCOMPARE(moment(2026, 5, 31), QLocale().standaloneMonthName(5));
        QCOMPARE(moment(2025, 6, 20), u"2025"_s);
    }

    void bands()
    {
        QCOMPARE(PlaceWords::band(u"x"_s, true), u"folders"_s);
        for (const QString &name : { u"a.jpg"_s, u"a.mp4"_s })
            QCOMPARE(PlaceWords::band(name, false), u"pictures"_s);
        for (const QString &name : { u"a.pdf"_s, u"a.txt"_s, u"a.md"_s, u"a.odt"_s, u"a.docx"_s, u"a.xlsx"_s })
            QCOMPARE(PlaceWords::band(name, false), u"documents"_s);
        for (const QString &name : { u"a.cpp"_s, u"a.zip"_s, u"a.mp3"_s, u"a.iso"_s, u"sans-type"_s })
            QCOMPARE(PlaceWords::band(name, false), u"rest"_s);
    }

    void selection()
    {
        // Un clic : la rangée seule, et elle devient l'ancre
        QVariantMap picked = PlaceLogic::pick({ 1, 2 }, 1, 4, false, false);
        QCOMPARE(rows(picked), QList<int>({ 4 }));
        QCOMPARE(picked.value(u"anchor"_s).toInt(), 4);
        // Ctrl : ajoute ou retire
        QCOMPARE(rows(PlaceLogic::pick({ 1, 2 }, 1, 4, false, true)), QList<int>({ 1, 2, 4 }));
        QCOMPARE(rows(PlaceLogic::pick({ 1, 2 }, 1, 2, false, true)), QList<int>({ 1 }));
        // Maj : de l'ancre à la rangée, l'ancre ne bouge pas
        picked = PlaceLogic::pick({ 5 }, 5, 2, true, false);
        QCOMPARE(rows(picked), QList<int>({ 2, 3, 4, 5 }));
        QCOMPARE(picked.value(u"anchor"_s).toInt(), 5);
        // Ctrl+Maj : la plage s'ajoute à la sélection
        QCOMPARE(rows(PlaceLogic::pick({ 9 }, 1, 3, true, true)), QList<int>({ 1, 2, 3, 9 }));
        // Sans ancre, Maj part de la rangée
        QCOMPARE(rows(PlaceLogic::pick({}, -1, 3, true, false)), QList<int>({ 3 }));
    }
};

QTEST_GUILESS_MAIN(TestPlaceLogic)

#include "tst_placelogic.moc"
