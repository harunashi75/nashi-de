#include "archivebackend.h"
#include "archivesession.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <archive.h>
#include <archive_entry.h>

using namespace Qt::StringLiterals;
using namespace ArchiveBackend;

class TestArchive : public QObject
{
    Q_OBJECT

    QTemporaryDir dir;

    QString path(const QString &name) const { return dir.filePath(name); }

    void write(const QString &name, const QByteArray &content)
    {
        QDir().mkpath(QFileInfo(path(name)).absolutePath());
        QFile file(path(name));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(content);
    }

    QByteArray read(const QString &name)
    {
        QFile file(path(name));
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("<absent>");
    }

    // Archive forgée avec des entrées que create() ne produirait jamais
    void forge(const QString &file, const QStringList &names, const char *passphrase = nullptr)
    {
        archive *a = archive_write_new();
        archive_write_set_format_zip(a);
        if (passphrase) {
            archive_write_set_options(a, "zip:encryption=aes256");
            archive_write_set_passphrase(a, passphrase);
        }
        QVERIFY(archive_write_open_filename(a, QFile::encodeName(file).constData()) == ARCHIVE_OK);
        for (const QString &name : names) {
            archive_entry *e = archive_entry_new();
            archive_entry_set_pathname(e, name.toUtf8().constData());
            archive_entry_set_filetype(e, AE_IFREG);
            archive_entry_set_perm(e, 0644);
            archive_entry_set_size(e, 4);
            archive_write_header(a, e);
            archive_write_data(a, "evil", 4);
            archive_entry_free(e);
        }
        archive_write_close(a);
        archive_write_free(a);
    }

private slots:
    void initTestCase()
    {
        QVERIFY(dir.isValid());
        write(u"src/photos/a.txt"_s, "alpha");
        write(u"src/photos/deep/b.bin"_s, QByteArray(300000, 'b'));
        write(u"src/.hidden"_s, "secret");
        write(u"src/readme.txt"_s, "lisez-moi é");
        QDir().mkpath(path(u"src/empty"_s));
        QVERIFY(QFile::link(u"readme.txt"_s, path(u"src/link"_s)));
        QFile script(path(u"src/run.sh"_s));
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\n");
        script.setPermissions(script.permissions() | QFileDevice::ExeOwner);
    }

    void names()
    {
        QCOMPARE(baseName(u"photos.tar.gz"_s), u"photos"_s);
        QCOMPARE(baseName(u"a.b.zip"_s), u"a.b"_s);
        QCOMPARE(baseName(u"notes.txt"_s), u"notes"_s);
        QVERIFY(isArchiveName(u"X.TGZ"_s));
        QVERIFY(!isArchiveName(u"x.txt"_s));
        QVERIFY(isUnsafePath(u"../x"_s));
        QVERIFY(isUnsafePath(u"a/../../x"_s));
        QVERIFY(isUnsafePath(u"/etc/passwd"_s));
        QVERIFY(!isUnsafePath(u"a/b..c/d"_s));
    }

    void roundTrip_data()
    {
        QTest::addColumn<QString>("name");
        for (const auto &format : formats())
            QTest::newRow(qPrintable(format.id)) << (u"rt"_s + format.extension);
    }

    void roundTrip()
    {
        QFETCH(QString, name);
        const QString file = path(name);
        QFile::remove(file);
        qint64 last = 0;
        const Outcome made = create(file, {path(u"src"_s)}, nullptr, [&last](qint64 done) { last = done; });
        QVERIFY2(made.error.isEmpty(), qPrintable(made.error));
        QVERIFY(QFile::exists(file));
        QVERIFY(!QFile::exists(file + u".part"_s));
        QVERIFY(last >= 300000);

        const Listing listing = list(file);
        QVERIFY2(listing.error.isEmpty(), qPrintable(listing.error));
        QStringList paths;
        for (const auto &entry : listing.entries)
            paths << entry.path;
        QVERIFY(paths.contains(u"src/photos/deep/b.bin"_s));
        QVERIFY(paths.contains(u"src/.hidden"_s));
        QVERIFY(paths.contains(u"src/empty"_s));
        QVERIFY(!listing.needsPassword);

        const QString out = path(u"out-"_s + name);
        QDir().mkpath(out);
        const Outcome got = extract(file, out);
        QVERIFY2(got.error.isEmpty(), qPrintable(got.error));
        QCOMPARE(read(u"out-"_s + name + u"/src/photos/a.txt"_s), QByteArray("alpha"));
        QCOMPARE(read(u"out-"_s + name + u"/src/photos/deep/b.bin"_s), QByteArray(300000, 'b'));
        QCOMPARE(read(u"out-"_s + name + u"/src/readme.txt"_s), QByteArray("lisez-moi é"));
        QVERIFY(QFileInfo(out + u"/src/empty"_s).isDir());
        QVERIFY(QFileInfo(out + u"/src/run.sh"_s).isExecutable());
        // Le lien reste un lien
        if (!name.endsWith(u".7z"_s)) {
            QVERIFY(QFileInfo(out + u"/src/link"_s).isSymLink());
            QCOMPARE(QFileInfo(out + u"/src/link"_s).symLinkTarget(), QFileInfo(out + u"/src/readme.txt"_s).absoluteFilePath());
        }
    }

    void refusesExistingOutput()
    {
        write(u"taken.zip"_s, "x");
        const Outcome outcome = create(path(u"taken.zip"_s), {path(u"src/readme.txt"_s)});
        QVERIFY(!outcome.error.isEmpty());
        QCOMPARE(read(u"taken.zip"_s), QByteArray("x"));
    }

    void failsCleanlyOnMissingSource()
    {
        const Outcome outcome = create(path(u"gone.zip"_s), {path(u"nope"_s)});
        QVERIFY(!outcome.error.isEmpty());
        QVERIFY(!QFile::exists(path(u"gone.zip"_s)));
        QVERIFY(!QFile::exists(path(u"gone.zip.part"_s)));
    }

    void cancelRemovesPartialArchive()
    {
        std::atomic_bool cancel(true);
        const Outcome outcome = create(path(u"cancelled.zip"_s), {path(u"src"_s)}, &cancel);
        QVERIFY(outcome.cancelled);
        QVERIFY(!QFile::exists(path(u"cancelled.zip"_s)));
        QVERIFY(!QFile::exists(path(u"cancelled.zip.part"_s)));
    }

    void selectedExtraction()
    {
        const QString file = path(u"rt.zip"_s);
        const QString out = path(u"selected"_s);
        QDir().mkpath(out);
        const Outcome got = extract(file, out, {u"src/photos/deep"_s, u"src/readme.txt"_s});
        QVERIFY(got.error.isEmpty());
        QVERIFY(QFile::exists(out + u"/src/photos/deep/b.bin"_s));
        QVERIFY(QFile::exists(out + u"/src/readme.txt"_s));
        QVERIFY(!QFile::exists(out + u"/src/photos/a.txt"_s));
        QVERIFY(!QFile::exists(out + u"/src/.hidden"_s));
    }

    void neverEscapesDestinationNorOverwrites()
    {
        const QString evil = path(u"evil.zip"_s);
        forge(evil, {u"../escaped.txt"_s, u"a/../../escaped2.txt"_s, u"/tmp/nashi-absolute-test.txt"_s, u"keep.txt"_s,
                     u"fine.txt"_s});
        write(u"dest/keep.txt"_s, "mine");
        QVERIFY(!QFile::exists(u"/tmp/nashi-absolute-test.txt"_s));

        const Outcome got = extract(evil, path(u"dest"_s));
        QVERIFY2(got.error.isEmpty(), qPrintable(got.error));
        QVERIFY(!QFile::exists(path(u"escaped.txt"_s)));
        QVERIFY(!QFile::exists(path(u"escaped2.txt"_s)));
        QVERIFY(!QFile::exists(u"/tmp/nashi-absolute-test.txt"_s));
        QCOMPARE(read(u"dest/keep.txt"_s), QByteArray("mine"));
        QCOMPARE(read(u"dest/fine.txt"_s), QByteArray("evil"));
        QVERIFY(got.skipped >= 3);
    }

    void passwordProtected()
    {
        const QString file = path(u"locked.zip"_s);
        forge(file, {u"secret.txt"_s}, "sésame");

        const Listing plain = list(file);
        QVERIFY(plain.needsPassword);

        QDir().mkpath(path(u"locked-out"_s));
        const Outcome refused = extract(file, path(u"locked-out"_s));
        QVERIFY(!refused.error.isEmpty());
        QVERIFY(refused.needsPassword);
        QVERIFY(!QFile::exists(path(u"locked-out/secret.txt"_s)) || read(u"locked-out/secret.txt"_s) != "evil");

        const Outcome wrong = extract(file, path(u"locked-out"_s), {}, u"faux"_s);
        QVERIFY(!wrong.error.isEmpty());

        QDir().mkpath(path(u"locked-ok"_s));
        const Outcome right = extract(file, path(u"locked-ok"_s), {}, u"sésame"_s);
        QVERIFY2(right.error.isEmpty(), qPrintable(right.error));
        QCOMPARE(read(u"locked-ok/secret.txt"_s), QByteArray("evil"));
    }

    void notAnArchive()
    {
        write(u"plain.zip"_s, "ceci n'est pas une archive");
        const Listing listing = list(path(u"plain.zip"_s));
        QVERIFY(!listing.error.isEmpty());
        QVERIFY(listing.entries.isEmpty());
        QVERIFY(!list(path(u"missing.zip"_s)).error.isEmpty());
    }

    void sessionBrowsesAndExtracts()
    {
        ArchiveSession session;
        QSignalSpy failed(&session, &ArchiveSession::failed);
        session.open(QUrl::fromLocalFile(path(u"rt.tar.gz"_s)));
        QVERIFY(session.waitIdle());
        QVERIFY(session.hasArchive());
        QCOMPARE(session.archiveName(), u"rt.tar.gz"_s);
        QVERIFY(session.fileCount() >= 4);

        // Une racine unique « src » : on y entre pour voir ses dossiers d'abord
        QCOMPARE(session.rows().size(), 1);
        session.enter(u"src"_s);
        const QVariantList rows = session.rows();
        QVERIFY(rows.size() >= 5);
        QVERIFY(rows.first().toMap().value(u"isDir"_s).toBool());
        QStringList names;
        for (const auto &row : rows)
            names << row.toMap().value(u"name"_s).toString();
        QVERIFY(names.indexOf(u"photos"_s) < names.indexOf(u"readme.txt"_s));
        session.enter(u"src/photos"_s);
        session.up();
        QCOMPARE(session.folder(), u"src"_s);

        // Racine unique : pas de dossier en plus autour
        QDir().mkpath(path(u"sess"_s));
        QSignalSpy done(&session, &ArchiveSession::done);
        session.extract(QUrl::fromLocalFile(path(u"sess"_s)), {}, true);
        QVERIFY(session.waitIdle());
        QVERIFY(failed.isEmpty());
        QCOMPARE(done.size(), 1);
        QVERIFY(QFile::exists(path(u"sess/src/readme.txt"_s)));
    }

    void sessionAddsSubfolderForSeveralRoots()
    {
        write(u"multi/x.txt"_s, "x");
        write(u"multi/y.txt"_s, "y");
        const QString file = path(u"multi.zip"_s);
        QVERIFY(create(file, {path(u"multi/x.txt"_s), path(u"multi/y.txt"_s)}).error.isEmpty());
        ArchiveSession session;
        session.open(QUrl::fromLocalFile(file));
        QVERIFY(session.waitIdle());
        QDir().mkpath(path(u"multi-out"_s));
        session.extract(QUrl::fromLocalFile(path(u"multi-out"_s)), {}, true);
        QVERIFY(session.waitIdle());
        QVERIFY(QFile::exists(path(u"multi-out/multi/x.txt"_s)));
        // Une seconde extraction ne touche pas la première
        session.extract(QUrl::fromLocalFile(path(u"multi-out"_s)), {}, true);
        QVERIFY(session.waitIdle());
        QVERIFY(QFile::exists(path(u"multi-out/multi 2/y.txt"_s)));
    }

    void sessionCreates()
    {
        ArchiveSession session;
        QSignalSpy failed(&session, &ArchiveSession::failed);
        QCOMPARE(session.suggestedName(), u"Archive"_s);
        session.stage({QUrl::fromLocalFile(path(u"src/photos"_s)), QUrl::fromLocalFile(path(u"src/readme.txt"_s)),
                       QUrl::fromLocalFile(path(u"src/photos"_s)), QUrl(u"https://example.com/x"_s)});
        QCOMPARE(session.staged().size(), 2);
        session.unstage(1);
        QCOMPARE(session.staged().size(), 1);
        QCOMPARE(session.suggestedName(), u"photos"_s);

        session.createArchive(QUrl::fromLocalFile(dir.path()), u"a/b"_s, u"zip"_s);
        QCOMPARE(failed.size(), 1);

        QSignalSpy done(&session, &ArchiveSession::done);
        session.createArchive(QUrl::fromLocalFile(dir.path()), u"made"_s, u"tar.zst"_s);
        QVERIFY(session.waitIdle());
        QTRY_VERIFY(session.hasArchive());
        QVERIFY(QFile::exists(path(u"made.tar.zst"_s)));
        QVERIFY(session.staged().isEmpty());
        QCOMPARE(failed.size(), 1);
        QVERIFY(!done.isEmpty());

        // Même nom : refus, rien d'écrasé
        session.stage({QUrl::fromLocalFile(path(u"src/readme.txt"_s))});
        session.createArchive(QUrl::fromLocalFile(dir.path()), u"made.tar.zst"_s, u"tar.zst"_s);
        QVERIFY(session.waitIdle());
        QCOMPARE(failed.size(), 2);
    }

    void sessionAsksForPassword()
    {
        const QString file = path(u"locked.zip"_s);
        ArchiveSession session;
        QSignalSpy asked(&session, &ArchiveSession::passwordRequested);
        QSignalSpy failed(&session, &ArchiveSession::failed);
        session.open(QUrl::fromLocalFile(file));
        QVERIFY(session.waitIdle());
        // Zip chiffré : les noms se lisent, l'extraction demandera le mot de passe
        QVERIFY(session.hasArchive());
        QVERIFY(session.needsPassword());

        QDir().mkpath(path(u"lk"_s));
        session.extract(QUrl::fromLocalFile(path(u"lk"_s)));
        QVERIFY(session.waitIdle());
        QCOMPARE(asked.size(), 1);
        QVERIFY(!failed.isEmpty());

        QSignalSpy done(&session, &ArchiveSession::done);
        session.retryWithPassword(u"sésame"_s);
        QVERIFY(session.waitIdle());
        QCOMPARE(done.size(), 1);
        QCOMPARE(read(u"lk/secret.txt"_s), QByteArray("evil"));
    }
};

QTEST_GUILESS_MAIN(TestArchive)
#include "tst_archive.moc"
