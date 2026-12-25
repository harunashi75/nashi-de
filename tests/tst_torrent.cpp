// Transferts de Nashi Torrent avec de vrais .torrent fabriqués sur place.
// Tout reste sur la machine : ni DHT, ni traqueur, ni découverte.

#include "torrentsession.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <libtorrent/create_torrent.hpp>

using namespace Qt::StringLiterals;

namespace {

TorrentSession::Options options(const QString &root, const QString &name)
{
    TorrentSession::Options result;
    result.stateDir = root + u'/' + name + u"-etat"_s;
    result.savePath = root + u'/' + name;
    result.listenInterfaces = u"127.0.0.1:0"_s;
    result.discovery = false;
    return result;
}

QVariant value(const TorrentSession &session, int role, int row = 0)
{
    return session.data(session.index(row), role);
}

// Un fichier et son .torrent
QString makeTorrent(const QString &folder, const QString &name)
{
    QDir().mkpath(folder);
    QFile file(folder + u'/' + name);
    if (!file.open(QIODevice::WriteOnly))
        return {};
    QByteArray block(64 * 1024, '\0');
    for (int i = 0; i < 32; ++i) {
        block.fill(char('a' + i % 26));
        file.write(block);
    }
    file.close();

    std::vector<lt::create_file_entry> files = lt::list_files(QFile::encodeName(file.fileName()).toStdString());
    lt::create_torrent torrent(std::move(files));
    lt::set_piece_hashes(torrent, QFile::encodeName(folder).toStdString());
    const std::vector<char> data = torrent.generate_buf();
    QFile out(folder + u'/' + name + u".torrent"_s);
    if (!out.open(QIODevice::WriteOnly))
        return {};
    out.write(data.data(), qint64(data.size()));
    return out.fileName();
}

}

class TestTorrent : public QObject
{
    Q_OBJECT

private slots:
    void refusesWhatIsNotATorrent()
    {
        QTemporaryDir root;
        TorrentSession session(options(root.path(), u"a"_s));
        QVERIFY(!session.add(u"magnet:?xt=rien"_s).isEmpty());
        QVERIFY(!session.add(u"https://exemple.invalid/x"_s).isEmpty());
        QFile bad(root.filePath(u"abime.torrent"_s));
        QVERIFY(bad.open(QIODevice::WriteOnly));
        bad.write("pas un torrent");
        bad.close();
        QVERIFY(!session.add(bad.fileName()).isEmpty());
        QCOMPARE(session.count(), 0);
    }

    // Un magnet reste dans la liste, avec sa pause, d'un lancement à l'autre
    void keepsTransfers()
    {
        QTemporaryDir root;
        const QString magnet = u"magnet:?xt=urn:btih:0123456789abcdef0123456789abcdef01234567&dn=Essai"_s;
        {
            TorrentSession session(options(root.path(), u"a"_s));
            QCOMPARE(session.describe(magnet), u"Essai"_s);
            QCOMPARE(session.add(magnet), QString());
            QVERIFY(!session.add(magnet).isEmpty()); // déjà là
            QCOMPARE(session.count(), 1);
            QCOMPARE(value(session, TorrentSession::NameRole).toString(), u"Essai"_s);
            QTRY_COMPARE(value(session, TorrentSession::StateRole).toString(), u"metadata"_s);
            QCOMPARE(session.underway()->rowCount(), 1);
            session.setPaused(value(session, TorrentSession::IdRole).toInt(), true);
            QTRY_COMPARE(value(session, TorrentSession::StateRole).toString(), u"paused"_s);
            // Il change de moment tout de suite, et n'est que dans un seul
            QCOMPARE(session.underway()->rowCount(), 0);
            QCOMPARE(session.waiting()->rowCount(), 1);
            QCOMPARE(session.arrived()->rowCount(), 0);
        }
        {
            TorrentSession session(options(root.path(), u"a"_s));
            QCOMPARE(session.count(), 1);
            QVERIFY(value(session, TorrentSession::PausedRole).toBool());
            session.remove(value(session, TorrentSession::IdRole).toInt(), false);
            QCOMPARE(session.count(), 0);
        }
        TorrentSession session(options(root.path(), u"a"_s));
        QCOMPARE(session.count(), 0);
    }

    // Un vrai téléchargement entre deux sessions locales, puis la suppression
    void downloads()
    {
        QTemporaryDir root;
        const QString torrent = makeTorrent(root.filePath(u"source"_s), u"image.iso"_s);
        QVERIFY(!torrent.isEmpty());

        TorrentSession seeder(options(root.path(), u"source"_s));
        seeder.setSeedAfter(true);
        QCOMPARE(seeder.add(torrent), QString());
        QTRY_COMPARE(value(seeder, TorrentSession::StateRole).toString(), u"seeding"_s);

        TorrentSession leecher(options(root.path(), u"dest"_s));
        QSignalSpy finished(&leecher, &TorrentSession::finished);
        QCOMPARE(leecher.add(torrent), QString());
        const int id = value(leecher, TorrentSession::IdRole).toInt();
        QTRY_COMPARE(value(leecher, TorrentSession::StateRole).toString(), u"downloading"_s);
        leecher.connectPeer(id, u"127.0.0.1"_s, seeder.listenPort());

        QTRY_COMPARE_WITH_TIMEOUT(finished.count(), 1, 30000);
        // Terminé sans partage : s'arrête de lui-même
        QTRY_COMPARE(value(leecher, TorrentSession::StateRole).toString(), u"done"_s);
        QCOMPARE(value(leecher, TorrentSession::ProgressRole).toDouble(), 1.0);
        QCOMPARE(leecher.underway()->rowCount(), 0);
        QCOMPARE(leecher.arrived()->rowCount(), 1);
        const QDateTime arrived = value(leecher, TorrentSession::FinishedAtRole).toDateTime();
        QVERIFY(arrived.isValid());
        QVERIFY(qAbs(arrived.secsTo(QDateTime::currentDateTime())) < 60);
        QFile received(root.filePath(u"dest/image.iso"_s));
        QFile sent(root.filePath(u"source/image.iso"_s));
        QVERIFY(received.open(QIODevice::ReadOnly));
        QVERIFY(sent.open(QIODevice::ReadOnly));
        QCOMPARE(received.readAll(), sent.readAll());

        leecher.remove(id, true);
        QTRY_VERIFY(!QFile::exists(root.filePath(u"dest/image.iso"_s)));
        QVERIFY(QFile::exists(root.filePath(u"source/image.iso"_s)));
    }
};

QTEST_GUILESS_MAIN(TestTorrent)
#include "tst_torrent.moc"
