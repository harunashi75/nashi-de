// Les objets et les verbes : ce que « ça » désigne, les verbes qui s'y
// appliquent, et ce qu'ils font (renommer, ranger, corbeille, annuler)

#include "intentengine.h"
#include "nashicore.h"
#include "objects.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace Core;

class TestObjects : public QObject
{
    Q_OBJECT

    // Dans le dossier de construction : sur le même disque que la corbeille
    QTemporaryDir m_dir { QCoreApplication::applicationDirPath() + u"/objects-XXXXXX"_s };
    Activities::Item m_active;
    QString m_download;
    QString m_clipboard;
    QString m_copied;
    QList<QStringList> m_ran;
    QString m_opened;

    Objects::Sources sources()
    {
        return {
            .active = [this] { return m_active; },
            .recentDownload = [this] { return m_download; },
            .clipboard = [this] { return m_clipboard; },
            .appName = [](const QString &id) { return id == u"org.nashi.Pdf"_s ? u"PDF"_s : id; },
            .run = [this](const QString &program, const QStringList &arguments) {
                m_ran.append(QStringList { program } + arguments);
                return true;
            },
            .copyText = [this](const QString &text) { m_copied = text; },
            .openPath = [this](const QString &path) { m_opened = path; return true; },
        };
    }

    QString make(const QString &name)
    {
        const QString path = m_dir.filePath(name);
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        file.open(QIODevice::WriteOnly);
        file.write("%PDF-1.4\n");
        return path;
    }

private slots:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        qputenv("XDG_DATA_HOME", m_dir.filePath(u"data"_s).toUtf8());
    }

    void init()
    {
        m_active = {};
        m_download.clear();
        m_clipboard.clear();
        m_copied.clear();
        m_ran.clear();
        m_opened.clear();
    }

    void openFileComesFirst()
    {
        const QString pdf = make(u"rapport.pdf"_s);
        m_active = { u"app"_s, u"org.nashi.Pdf"_s, u"rapport"_s, u"nashi-pdf"_s, { u"--page"_s, u"3"_s, pdf }, {} };
        m_download = make(u"autre.zip"_s);
        m_clipboard = u"bonjour"_s;
        const Objects objects(sources());
        const Objects::Thing thing = objects.current();
        QCOMPARE(thing.kind, u"file"_s);
        QCOMPARE(thing.path, pdf);
        QCOMPARE(thing.title, u"rapport.pdf"_s);
        QCOMPARE(thing.origin, u"ouvert dans PDF"_s);
        QVERIFY(Objects::verbs(thing).contains(u"print"_s));
    }

    void terminalFolderAndWebPage()
    {
        m_active = { u"app"_s, u"org.nashi.Terminal"_s, u"zsh"_s, u"nashi-terminal"_s,
                     { u"--workdir"_s, m_dir.path() }, {} };
        const Objects objects(sources());
        QCOMPARE(objects.current().kind, u"folder"_s);
        QVERIFY(!Objects::verbs(objects.current()).contains(u"send"_s));

        m_active = { u"web"_s, u"org.nashi.Web"_s, u"Nashi"_s, {}, {}, u"https://exemple.fr/a"_s };
        const Objects::Thing page = objects.current();
        QCOMPARE(page.kind, u"web"_s);
        QCOMPARE(page.url, u"https://exemple.fr/a"_s);
        QCOMPARE(Objects::verbs(page), (QStringList { u"send"_s, u"copy"_s, u"note"_s }));
    }

    void thenDownloadThenClipboard()
    {
        // Une app sans fichier ouvert ne désigne rien
        m_active = { u"app"_s, u"org.nashi.Settings"_s, u"Réglages"_s, u"nashi-settings"_s, {}, {} };
        m_download = make(u"facture.pdf"_s);
        m_clipboard = u"https://exemple.fr"_s;
        Objects objects(sources());
        QCOMPARE(objects.current().path, m_download);
        QCOMPARE(objects.current().origin, u"téléchargé"_s);

        m_download.clear();
        QCOMPARE(objects.current().kind, u"web"_s);
        m_clipboard = u"  la recette des crêpes "_s;
        QCOMPARE(objects.current().kind, u"text"_s);
        QCOMPARE(objects.current().text, u"la recette des crêpes"_s);
        QVERIFY(Objects::verbs(objects.current()).contains(u"search"_s));
        m_clipboard.clear();
        QVERIFY(objects.current().kind.isEmpty());
    }

    void classifies()
    {
        QCOMPARE(Objects::classify(u"file://"_s + make(u"a b.txt"_s), {}).kind, u"file"_s);
        QCOMPARE(Objects::classify(u"/nulle/part.txt"_s, {}).kind, u"text"_s);
        QCOMPARE(Objects::classify(u"http://a.fr un mot"_s, {}).kind, u"text"_s);
    }

    void showsOnlyFittingVerbs()
    {
        IntentEngine engine;
        NashiCore core(&engine);
        m_clipboard = u"des chats"_s;
        Objects objects(sources());
        objects.registerIn(core);
        const QVariantList rows = core.answers(u"object.show"_s);
        QStringList kinds;
        for (const QVariant &row : rows)
            kinds.append(row.toMap().value(u"kind"_s).toString());
        QCOMPARE(kinds, (QStringList { QString(), u"object.search"_s, u"object.send"_s, u"object.note"_s }));
        // La ligne porte sa cible : elle ne change pas si le presse-papiers change
        QCOMPARE(rows.at(1).toMap().value(u"value"_s).toString(), u"\ntext:des chats"_s);

        const QVariantList impossible = core.answers(u"object.print"_s);
        QCOMPARE(impossible.size(), 1);
        QVERIFY(impossible.first().toMap().value(u"kind"_s).toString().isEmpty());

        m_clipboard.clear();
        QCOMPARE(core.answers(u"object.show"_s).first().toMap().value(u"title"_s).toString(), u"Rien sous la main"_s);
        QVERIFY(core.request(u"object.compress"_s).value(u"failed"_s).toBool());
    }

    void renameKeepsExtensionAndUndoes()
    {
        IntentEngine engine;
        NashiCore core(&engine);
        const QString pdf = make(u"brouillon.pdf"_s);
        m_active = { u"app"_s, u"org.nashi.Pdf"_s, {}, u"nashi-pdf"_s, { pdf }, {} };
        Objects objects(sources());
        objects.registerIn(core);

        const QVariantList rows = core.answers(u"object.rename"_s, u"Budget 2027"_s);
        QCOMPARE(rows.first().toMap().value(u"title"_s).toString(), u"Renommer brouillon.pdf en Budget 2027.pdf"_s);
        const QVariantMap done = core.request(u"object.rename"_s, rows.first().toMap().value(u"value"_s).toString());
        QVERIFY2(!done.value(u"failed"_s).toBool(), qPrintable(done.value(u"message"_s).toString()));
        QVERIFY(QFile::exists(m_dir.filePath(u"Budget 2027.pdf"_s)));
        QVERIFY(!QFile::exists(pdf));

        QVERIFY(!core.undo().failed);
        QVERIFY(QFile::exists(pdf));
        QVERIFY(!QFile::exists(m_dir.filePath(u"Budget 2027.pdf"_s)));

        QVERIFY(core.request(u"object.rename"_s, u"a/b"_s).value(u"failed"_s).toBool());
        make(u"pris.pdf"_s);
        QVERIFY(core.request(u"object.rename"_s, u"pris"_s).value(u"failed"_s).toBool());
    }

    void moveToFolderAndUndo()
    {
        IntentEngine engine;
        NashiCore core(&engine);
        const QString file = make(u"note.txt"_s);
        const QString folder = m_dir.filePath(u"Rangement"_s);
        QDir().mkpath(folder);
        m_download = file;
        Objects objects(sources());
        objects.registerIn(core);

        QVERIFY(core.request(u"object.move"_s, m_dir.filePath(u"nulle-part"_s)).value(u"failed"_s).toBool());
        const QVariantMap done = core.request(u"object.move"_s, folder);
        QVERIFY2(!done.value(u"failed"_s).toBool(), qPrintable(done.value(u"message"_s).toString()));
        QVERIFY(QFile::exists(folder + u"/note.txt"_s));
        QVERIFY(!core.undo().failed);
        QVERIFY(QFile::exists(file));
        // Un dossier ne se range pas en lui-même
        m_download = folder;
        QVERIFY(core.request(u"object.move"_s, folder + u"/sous"_s).value(u"failed"_s).toBool());
        QDir().mkpath(folder + u"/sous"_s);
        QVERIFY(core.request(u"object.move"_s, folder + u"/sous"_s).value(u"failed"_s).toBool());
    }

    void trashAsksThenUndoes()
    {
        IntentEngine engine;
        NashiCore core(&engine);
        const QString file = make(u"vieux.txt"_s);
        m_download = file;
        Objects objects(sources());
        objects.registerIn(core);

        const QVariantMap asked = core.request(u"object.trash"_s);
        QVERIFY(asked.value(u"confirm"_s).toBool());
        QCOMPARE(asked.value(u"message"_s).toString(), u"Mettre vieux.txt à la corbeille ?"_s);
        QVERIFY(QFile::exists(file));
        QVERIFY(core.answers(u"object.trash"_s).first().toMap().value(u"confirm"_s).toBool());

        const QVariantMap done = core.request(u"object.trash"_s, {}, true);
        QVERIFY2(!done.value(u"failed"_s).toBool(), qPrintable(done.value(u"message"_s).toString()));
        QVERIFY(!QFile::exists(file));
        QVERIFY(!core.undo().failed);
        QVERIFY(QFile::exists(file));
        QVERIFY(QDir(m_dir.filePath(u"data/Trash/info"_s)).isEmpty());
    }

    void verbsReachTheirTools()
    {
        IntentEngine engine;
        NashiCore core(&engine);
        const QString pdf = make(u"devis.pdf"_s);
        m_download = pdf;
        Objects objects(sources());
        objects.registerIn(core);

        QVERIFY(core.request(u"object.compress"_s).value(u"opened"_s).toBool());
        QCOMPARE(m_ran.last(), (QStringList { u"nashi-archive"_s, u"--compress"_s, pdf }));
        core.request(u"object.send"_s, u"lea@exemple.fr"_s);
        QCOMPARE(m_ran.last(), (QStringList { u"xdg-email"_s, u"--subject"_s, u"devis.pdf"_s, u"--attach"_s, pdf,
                                              u"lea@exemple.fr"_s }));
        QVERIFY(core.request(u"object.send"_s, u"léa"_s).value(u"failed"_s).toBool());
        core.request(u"object.print"_s);
        QCOMPARE(m_ran.last(), (QStringList { u"lp"_s, pdf }));
        core.request(u"object.copy"_s);
        QCOMPARE(m_copied, pdf);
        core.request(u"object.reveal"_s);
        QCOMPARE(m_opened, m_dir.path());
    }

    void foldersByName()
    {
        QCOMPARE(Objects::folderFor(u"~/x"_s), QDir::homePath() + u"/x"_s);
        QCOMPARE(Objects::folderFor(u"Téléchargements"_s),
                 QStandardPaths::writableLocation(QStandardPaths::DownloadLocation));
        QVERIFY(Objects::folderFor(u"un dossier qui n'existe pas"_s).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestObjects)
#include "tst_objects.moc"
