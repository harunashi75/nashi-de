#include "inputmethodsettings.h"

#include <KConfig>
#include <KConfigGroup>

#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class TestInputMethodSettings : public QObject
{
    Q_OBJECT

    QTemporaryDir m_data;

    void writeEntry(const QString &name, const QByteArray &extra)
    {
        QFile file(m_data.filePath(u"applications/"_s + name + u".desktop"_s));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("[Desktop Entry]\nType=Application\nExec=true\nName=" + name.toUtf8() + '\n' + extra);
    }

private slots:
    void initTestCase()
    {
        // Configuration dans ~/.qttest, applications dans un dossier jetable
        QStandardPaths::setTestModeEnabled(true);
        QFile::remove(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u"/kwinrc"_s);
        qputenv("XDG_DATA_DIRS", m_data.path().toUtf8());
        QVERIFY(QDir(m_data.path()).mkpath(u"applications"_s));
        writeEntry(u"saisie"_s, "NoDisplay=true\nX-KDE-Wayland-VirtualKeyboard=true\n");
        writeEntry(u"autre"_s, "");
    }

    void listsAndWrites()
    {
        InputMethodSettings settings;
        const QString path = m_data.filePath(u"applications/saisie.desktop"_s);
        QCOMPARE(settings.methods().size(), 2);
        QCOMPARE(settings.methods().at(1).toMap().value(u"id"_s).toString(), path);
        QVERIFY(settings.current().isEmpty());

        settings.setCurrent(path);
        KConfig kwin(u"kwinrc"_s);
        QCOMPARE(kwin.group(u"Wayland"_s).readPathEntry("InputMethod", QString()), path);
        QCOMPARE(InputMethodSettings().current(), path);

        settings.setCurrent(QString());
        QVERIFY(InputMethodSettings().current().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestInputMethodSettings)
#include "tst_inputmethodsettings.moc"
