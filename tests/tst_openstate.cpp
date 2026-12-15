#include "openfiles.h"
#include "openstate.h"

#include <QCoreApplication>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

using namespace Qt::StringLiterals;

class TestOpenState : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QVERIFY(m_runtime.isValid());
        QVERIFY(QFile::setPermissions(m_runtime.path(),
            QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
        qputenv("XDG_RUNTIME_DIR", m_runtime.path().toUtf8());
    }

    void reads_what_was_written()
    {
        QVERIFY(!Nashi::OpenState::read(42, u"nashi-editor"_s));
        QVERIFY(Nashi::OpenState::write(42, u"nashi-editor"_s, { u"/tmp/a.txt"_s, u"/tmp/b é.txt"_s }));
        const auto read = Nashi::OpenState::read(42, u"nashi-editor"_s);
        QVERIFY(read);
        QCOMPARE(*read, QStringList({ u"/tmp/a.txt"_s, u"/tmp/b é.txt"_s }));
        // Un autre programme avec le même numéro
        QVERIFY(!Nashi::OpenState::read(42, u"nashi-reader"_s));
        QCOMPARE(QFile::permissions(Nashi::OpenState::path(42)) & (QFileDevice::ReadGroup | QFileDevice::ReadOther),
            QFileDevice::Permissions());
    }

    void nothing_shown_is_not_unknown()
    {
        QVERIFY(Nashi::OpenState::write(43, u"nashi-places"_s, {}));
        const auto read = Nashi::OpenState::read(43, u"nashi-places"_s);
        QVERIFY(read);
        QVERIFY(read->isEmpty());
    }

    void turns_urls_into_arguments()
    {
        const QStringList arguments = OpenFiles::arguments({
            QUrl::fromLocalFile(u"/tmp/mon film.mkv"_s), u"file:///tmp/x%23y.pdf"_s, u"/tmp/100%.txt"_s,
            QUrl(u"sftp://haru:secret@maison/films"_s), QString() });
        QCOMPARE(arguments, QStringList({ u"/tmp/mon film.mkv"_s, u"/tmp/x#y.pdf"_s, u"/tmp/100%.txt"_s,
            u"sftp://haru@maison/films"_s }));
    }

private:
    QTemporaryDir m_runtime;
};

QTEST_GUILESS_MAIN(TestOpenState)
#include "tst_openstate.moc"
