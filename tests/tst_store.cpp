#include "catalog.h"
#include "pacmanbackend.h"
#include "store.h"
#include "storelogic.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class StoreTest : public QObject
{
    Q_OBJECT

private slots:
    void categories();
    void kindWords();
    void ids();
    void packageNames();
    void wishes();
    void paragraphs();
    void permissions_data();
    void permissions();
    void pacmanProgress();
    void pacmanFailures();
    void search();
    void sizes();

    void catalogAliases();
    void storeFromArch();
    void storeFailure();

private:
    static StoreApp app(const QString &id, const QString &name, const QStringList &categories,
                        const QString &package = {}, const QString &ref = {})
    {
        StoreApp a;
        a.id = id;
        a.name = name;
        a.categories = categories;
        a.archPackage = package;
        a.flatpakRef = ref;
        a.summary = u"résumé de "_s + name;
        return a;
    }
};

void StoreTest::categories()
{
    QCOMPARE(StoreLogic::categories().first(), u"all"_s);
    QCOMPARE(StoreLogic::categoryOf({u"Network"_s, u"WebBrowser"_s}), u"internet"_s);
    QCOMPARE(StoreLogic::categoryOf({u"Graphics"_s, u"RasterGraphics"_s}), u"creation"_s);
    // Un jeu reste un jeu, même rangé aussi en « Graphics »
    QCOMPARE(StoreLogic::categoryOf({u"Graphics"_s, u"Game"_s}), u"games"_s);
    QCOMPARE(StoreLogic::categoryOf({u"Utility"_s}), u"tools"_s);
    QCOMPARE(StoreLogic::categoryOf({}), u"tools"_s);
    QCOMPARE(StoreLogic::categoryLabel(u"media"_s), u"son et vidéo"_s);
}

void StoreTest::kindWords()
{
    QCOMPARE(StoreLogic::kindWord({u"Network"_s, u"WebBrowser"_s}), u"navigateur"_s);
    QCOMPARE(StoreLogic::kindWord({u"Graphics"_s, u"2DGraphics"_s, u"RasterGraphics"_s}), u"dessin"_s);
    QCOMPARE(StoreLogic::kindWord({u"Utility"_s}), QString());
}

void StoreTest::ids()
{
    QCOMPARE(StoreLogic::normalizedId(u"com.valvesoftware.Steam.desktop"_s), u"com.valvesoftware.Steam"_s);
    QCOMPARE(StoreLogic::normalizedId(u"org.kde.krita"_s), u"org.kde.krita"_s);
}

void StoreTest::packageNames()
{
    QVERIFY(StoreLogic::validPackageName(u"firefox"_s));
    QVERIFY(StoreLogic::validPackageName(u"lib32-mesa"_s));
    QVERIFY(StoreLogic::validPackageName(u"gtk+3"_s));
    QVERIFY(StoreLogic::validPackageName(u"python-pyqt6"_s));
    // Jamais une option, un chemin ou un motif
    QVERIFY(!StoreLogic::validPackageName(u"-Syu"_s));
    QVERIFY(!StoreLogic::validPackageName(u"--overwrite=*"_s));
    QVERIFY(!StoreLogic::validPackageName(u"../etc/passwd"_s));
    QVERIFY(!StoreLogic::validPackageName(u"a b"_s));
    QVERIFY(!StoreLogic::validPackageName(u""_s));
    QVERIFY(!StoreLogic::validPackageName(u".hidden"_s));
}

void StoreTest::wishes()
{
    QCOMPARE(StoreLogic::wishCategories(u"navigateur"_s), QStringList{u"WebBrowser"_s});
    QCOMPARE(StoreLogic::wishCategories(u"Dessiner"_s).first(), u"RasterGraphics"_s);
    QCOMPARE(StoreLogic::wishCategories(u"jouer"_s), QStringList{u"Game"_s});
    QCOMPARE(StoreLogic::wishCategories(u"browser"_s), QStringList{u"WebBrowser"_s});
    QVERIFY(StoreLogic::wishCategories(u"firefox"_s).isEmpty());
    // Avec les articles et les tournures de la ligne
    QCOMPARE(StoreLogic::wishCategories(u"un navigateur"_s), QStringList{u"WebBrowser"_s});
    QCOMPARE(StoreLogic::wishCategories(u"de quoi jouer"_s), QStringList{u"Game"_s});
    QCOMPARE(StoreLogic::wishCategories(u"un logiciel pour dessiner"_s).first(), u"RasterGraphics"_s);
    QCOMPARE(StoreLogic::wishCategories(u"an app to draw"_s).first(), u"RasterGraphics"_s);
    QCOMPARE(StoreLogic::bareQuery(u"le navigateur"_s), u"navigateur"_s);
    QCOMPARE(StoreLogic::bareQuery(u"Firefox"_s), u"firefox"_s);
    QCOMPARE(StoreLogic::bareQuery(u"l’Éditeur"_s), u"editeur"_s);
}

void StoreTest::paragraphs()
{
    const QStringList text = StoreLogic::paragraphs(
        u"<p>Un atelier de <em>peinture</em>.</p><ul><li>Pinceaux</li><li>Calques</li></ul><p>Libre.</p>"_s);
    QCOMPARE(text, (QStringList{u"Un atelier de peinture."_s, u"· Pinceaux"_s, u"· Calques"_s, u"Libre."_s}));
    QVERIFY(StoreLogic::paragraphs(QString()).isEmpty());
}

void StoreTest::permissions_data()
{
    QTest::addColumn<QByteArray>("metadata");
    QTest::addColumn<QString>("files");
    QTest::addColumn<bool>("network");
    QTest::addColumn<bool>("wide");

    QTest::newRow("navigateur")
        << QByteArray("[Application]\nname=org.mozilla.firefox\n\n[Context]\nshared=network;ipc;\n"
                      "sockets=wayland;pulseaudio;\nfilesystems=xdg-download;\n")
        << u"Téléchargements seulement"_s << true << false;
    QTest::newRow("dessin")
        << QByteArray("[Context]\nsockets=wayland;\nfilesystems=xdg-pictures:ro;xdg-documents;\n")
        << u"Images, Documents"_s << false << false;
    QTest::newRow("tout")
        << QByteArray("[Context]\nshared=network;\nfilesystems=host;\n")
        << u"tous"_s << true << true;
    QTest::newRow("rien")
        << QByteArray("[Context]\nsockets=wayland;\n")
        << u"seulement ceux que tu lui donnes"_s << false << false;
}

void StoreTest::permissions()
{
    QFETCH(QByteArray, metadata);
    QFETCH(QString, files);
    QFETCH(bool, network);
    QFETCH(bool, wide);

    const auto list = StoreLogic::flatpakPermissions(metadata);
    QVERIFY(list.size() >= 2);
    QCOMPARE(list.at(0).what, u"tes fichiers"_s);
    QCOMPARE(list.at(0).reach, files);
    QCOMPARE(list.at(0).wide, wide);
    QCOMPARE(list.at(1).what, u"le réseau"_s);
    QCOMPARE(list.at(1).none, !network);

    QVERIFY(StoreLogic::flatpakPermissions({}).isEmpty());
    // Qui peut parler à Flatpak sort de son bac à sable
    const auto escape = StoreLogic::flatpakPermissions("[Context]\n[Session Bus Policy]\norg.freedesktop.Flatpak=talk\n");
    QVERIFY(std::any_of(escape.cbegin(), escape.cend(), [](const auto &p) { return p.wide && p.what == u"son bac à sable"_s; }));
}

void StoreTest::pacmanProgress()
{
    StoreLogic::PacmanProgress p;
    QCOMPARE(p.fraction(), -1.0);
    QVERIFY(!p.read(u"resolving dependencies..."_s));
    QVERIFY(p.read(u"Packages (4) a-1  b-1  c-1  krita-5"_s));
    QCOMPARE(p.total, 4);
    QCOMPARE(p.fraction(), 0.0);
    QVERIFY(p.read(u" downloading a..."_s));
    QVERIFY(p.read(u" downloading b..."_s));
    QCOMPARE(p.fraction(), 2 / 8.0);
    QVERIFY(p.read(u"( 1/4) installing a"_s));
    QCOMPARE(p.fraction(), 5 / 8.0);
    QVERIFY(p.read(u"(4/4) installing krita"_s));
    QCOMPARE(p.fraction(), 1.0);
    QVERIFY(p.read(u"error: failed to commit transaction (conflicting files)"_s));
    QCOMPARE(p.error, u"failed to commit transaction (conflicting files)"_s);
}

void StoreTest::pacmanFailures()
{
    QVERIFY(StoreLogic::pacmanFailure(126, {}).contains(u"mot de passe"_s));
    QVERIFY(StoreLogic::pacmanFailure(1, u"failed to init transaction (unable to lock database)"_s).contains(u"autre installation"_s));
    QVERIFY(StoreLogic::pacmanFailure(1, u"target not found: foo"_s).contains(u"à jour"_s));
    QVERIFY(StoreLogic::pacmanFailure(1, u"failed to prepare transaction (could not satisfy dependencies)"_s).contains(u"besoin"_s));
    QVERIFY(StoreLogic::pacmanFailure(1, u"something odd"_s).contains(u"something odd"_s));
}

void StoreTest::search()
{
    using StoreLogic::searchScore;
    QCOMPARE(searchScore(u"firefox"_s, u"Firefox"_s, {}), 100);
    QVERIFY(searchScore(u"fire"_s, u"Firefox"_s, {}) > searchScore(u"fox"_s, u"Firefox"_s, {}));
    QVERIFY(searchScore(u"studio"_s, u"OBS Studio"_s, {}) > 0);
    QVERIFY(searchScore(u"eleve"_s, u"Élève"_s, {}) > 0);
    QCOMPARE(searchScore(u"peinture"_s, u"Krita"_s, u"peinture numérique"_s), 20);
    QCOMPARE(searchScore(u"zz"_s, u"Krita"_s, u"peinture"_s), 0);
    // Rien de cherché : tout passe
    QCOMPARE(searchScore(QString(), u"Krita"_s, {}), 1);
}

void StoreTest::sizes()
{
    QCOMPARE(StoreLogic::pacmanSize(u"260.50 MiB"_s), qint64(260.5 * 1024 * 1024));
    QCOMPARE(StoreLogic::pacmanSize(u"1.00 GiB"_s), qint64(1024LL * 1024 * 1024));
    QCOMPARE(StoreLogic::pacmanSize(u"nothing"_s), qint64(0));
    QVERIFY(StoreLogic::sizeText(0).isEmpty());
    QVERIFY(!StoreLogic::sizeText(98'000'000).isEmpty());
}

void StoreTest::catalogAliases()
{
    StoreCatalog catalog;
    StoreApp retro = app(u"com.libretro.RetroArch"_s, u"RetroArch"_s, {u"Game"_s}, u"retroarch"_s);
    retro.aliases = {u"org.libretro.RetroArch"_s};
    catalog.setApps({retro});
    QVERIFY(catalog.app(u"org.libretro.RetroArch"_s));
    QVERIFY(catalog.app(u"ORG.LIBRETRO.RETROARCH"_s));
    QCOMPARE(catalog.byArchPackage(u"retroarch"_s)->id, u"com.libretro.RetroArch"_s);
    // Un paquet disparu des dépôts : l'app sans autre source disparaît
    catalog.keepArchPackages({});
    QVERIFY(!catalog.app(u"com.libretro.RetroArch"_s));
}

void StoreTest::storeFromArch()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    qputenv("STORE_FAKE_DIR", dir.path().toUtf8());
    QFile installed(dir.filePath(u"installed"_s));
    QVERIFY(installed.open(QIODevice::WriteOnly));
    installed.write("vlc\n");
    installed.close();

    StoreCatalog catalog;
    PacmanBackend pacman;
    pacman.setPrograms(QStringLiteral(NASHI_STORE_FAKE "/pacman"), {QStringLiteral(NASHI_STORE_FAKE "/helper")}, {});
    Store store(&catalog, nullptr, &pacman);
    QSignalSpy changed(&store, &Store::changed);
    pacman.refresh();
    QVERIFY(changed.wait());
    catalog.setApps({
        app(u"org.videolan.VLC"_s, u"VLC"_s, {u"AudioVideo"_s, u"Video"_s, u"Player"_s}, u"vlc"_s),
        app(u"org.kde.krita"_s, u"Krita"_s, {u"Graphics"_s, u"RasterGraphics"_s}, u"krita"_s),
        // Plus dans les dépôts : n'apparaît pas
        app(u"org.example.Ghost"_s, u"Ghost"_s, {u"Utility"_s}, u"ghost"_s),
    });
    QTRY_VERIFY(store.ready());

    QCOMPARE(store.installedCount(), 1);
    // Ghost part quand pacman -Si a dit qu'il n'est plus dans les dépôts
    QTRY_COMPARE(store.discover(u"all"_s, {}).size(), 2);
    QCOMPARE(store.discover(u"creation"_s, {}).size(), 1);
    QCOMPARE(store.discover(u"all"_s, u"dessiner"_s).first().toMap().value(u"name"_s), u"Krita"_s);

    const QVariantMap krita = store.details(u"org.kde.krita"_s);
    QCOMPARE(krita.value(u"source"_s), u"arch"_s);
    QCOMPARE(krita.value(u"version"_s), u"1.0-1"_s);
    QCOMPARE(krita.value(u"installed"_s).toBool(), false);
    QCOMPARE(krita.value(u"kind"_s), u"dessin"_s);
    QCOMPARE(krita.value(u"permissions"_s).toList().size(), 1);

    const QVariantList found = store.find(u"krita"_s);
    QVERIFY(found.first().toMap().value(u"exact"_s).toBool());

    // Installer : en cours, une jauge, puis installé
    QSignalSpy done(&store, &Store::done);
    QVERIFY(store.install(u"org.kde.krita"_s));
    QVERIFY(store.details(u"org.kde.krita"_s).value(u"busy"_s).toBool());
    // Pas deux fois la même opération
    QVERIFY(!store.install(u"org.kde.krita"_s));
    QVERIFY(done.wait());
    QCOMPARE(done.first().at(0), u"org.kde.krita"_s);
    QCOMPARE(done.first().at(1), u"install"_s);
    QCOMPARE(done.first().at(2).toBool(), true);
    QCOMPARE(store.installedCount(), 2);
    QVERIFY(!store.details(u"org.kde.krita"_s).value(u"busy"_s).toBool());

    // Puis le retirer
    done.clear();
    QVERIFY(store.remove(u"org.kde.krita"_s));
    QVERIFY(done.wait());
    QCOMPARE(done.first().at(2).toBool(), true);
    QCOMPARE(store.installedCount(), 1);
    // Ce qui n'est pas là ne se retire pas
    QVERIFY(!store.remove(u"org.kde.krita"_s));
}

void StoreTest::storeFailure()
{
    QTemporaryDir dir;
    qputenv("STORE_FAKE_DIR", dir.path().toUtf8());
    QFile installed(dir.filePath(u"installed"_s));
    QVERIFY(installed.open(QIODevice::WriteOnly));
    installed.close();

    StoreCatalog catalog;
    PacmanBackend pacman;
    pacman.setPrograms(QStringLiteral(NASHI_STORE_FAKE "/pacman"), {QStringLiteral(NASHI_STORE_FAKE "/helper")}, {});
    Store store(&catalog, nullptr, &pacman);
    pacman.refresh();
    catalog.setApps({app(u"org.example.Broken"_s, u"Broken"_s, {u"Utility"_s}, u"broken"_s)});
    QTRY_VERIFY(store.ready());

    QSignalSpy done(&store, &Store::done);
    QVERIFY(store.install(u"org.example.Broken"_s));
    QVERIFY(done.wait());
    QCOMPARE(done.first().at(2).toBool(), false);
    QVERIFY(done.first().at(3).toString().contains(u"conflit"_s));
    QCOMPARE(store.installedCount(), 0);
}

QTEST_GUILESS_MAIN(StoreTest)
#include "tst_store.moc"
