// Retrouver un dossier ou un fichier depuis un chemin tapé (src/pathresolve.cpp)

#include "pathresolve.h"

#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class TestPathResolve : public QObject
{
    Q_OBJECT

    QTemporaryDir m_home;

    void make(const QString &relative, bool folder = true)
    {
        const QString path = m_home.filePath(relative);
        if (folder) {
            QVERIFY(QDir().mkpath(path));
        } else {
            QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
            QFile file(path);
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
    }

private slots:
    void initTestCase()
    {
        QVERIFY(m_home.isValid());
        // Les dossiers connus (Downloads…) viennent du dossier personnel
        qputenv("HOME", m_home.path().toUtf8());
        qputenv("XDG_DOWNLOAD_DIR", m_home.filePath(u"Downloads"_s).toUtf8());
        QStandardPaths::setTestModeEnabled(false);
        make(u"Downloads/archnashi"_s);
        make(u"Downloads/archnashi/README.md"_s, false);
        make(u"Documents/Thèse"_s);
        make(u"projets/nashi"_s);
    }

    void exact()
    {
        const QString path = m_home.filePath(u"Downloads/archnashi"_s);
        QCOMPARE(PathResolve::resolve(path, m_home.path()), path);
        QCOMPARE(PathResolve::resolve(u"~/Downloads/archnashi"_s, m_home.path()), path);
    }

    void relativeToHome()
    {
        QCOMPARE(PathResolve::resolve(u"projets/nashi"_s, m_home.path()), m_home.filePath(u"projets/nashi"_s));
    }

    void caseAndAccents()
    {
        QCOMPARE(PathResolve::resolve(u"documents/these"_s, m_home.path()), m_home.filePath(u"Documents/Thèse"_s));
        QCOMPARE(PathResolve::resolve(u"~/PROJETS/Nashi"_s, m_home.path()), m_home.filePath(u"projets/nashi"_s));
    }

    void file()
    {
        const QString path = m_home.filePath(u"Downloads/archnashi/README.md"_s);
        QCOMPARE(PathResolve::resolve(u"~/Downloads/archnashi/readme.md"_s, m_home.path()), path);
    }

    void approximateAbsolute()
    {
        // « /home/downloads/archnashi » : il n'y a pas de /home/downloads
        QCOMPARE(PathResolve::resolve(u"/home/downloads/archnashi"_s, m_home.path()),
                 m_home.filePath(u"Downloads/archnashi"_s));
        QCOMPARE(PathResolve::resolve(u"/home/haru/projets/nashi"_s, m_home.path()),
                 m_home.filePath(u"projets/nashi"_s));
    }

    void unknown()
    {
        QVERIFY(PathResolve::resolve(u"/home/downloads/introuvable"_s, m_home.path()).isEmpty());
        QVERIFY(PathResolve::resolve(u""_s, m_home.path()).isEmpty());
        QVERIFY(PathResolve::resolve(u"rien/du/tout"_s, m_home.path()).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestPathResolve)
#include "tst_pathresolve.moc"
