// La langue de Nashi (B5.4) : le réglage, Nashi Core qui l'annonce, et les
// applications qui se retraduisent sans relancer. Sur un bus privé
// (dbus-run-session) et un dossier de configuration jetable : la vraie
// session n'est jamais touchée.
#include "coreservice.h"
#include "intentengine.h"
#include "language.h"
#include "nashicore.h"
#include "permissions.h"
#include "permissionstore.h"
#include "translations.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QQmlApplicationEngine>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Core;
using namespace Qt::StringLiterals;

class LanguageTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QVERIFY(m_config.isValid());
        // Avant tout QSettings : c'est lu une fois
        qputenv("XDG_CONFIG_HOME", m_config.path().toLocal8Bit());
        QLocale::setDefault(QLocale(QLocale::French, QLocale::France));
    }

    void init()
    {
        QSettings(u"Nashi"_s, u"NashiDesktop"_s).clear();
    }

    void languages_come_from_the_catalogs()
    {
        const QStringList languages = Nashi::interfaceLanguages();
        QCOMPARE(languages.value(0), u"fr"_s);
        QVERIFY(languages.contains(u"en"_s));
    }

    void the_setting_is_written_and_read()
    {
        QCOMPARE(Nashi::interfaceLanguage(), QString());
        QVERIFY(Nashi::writeInterfaceLanguage(u"en"_s));
        QCOMPARE(Nashi::interfaceLanguage(), u"en"_s);
        QCOMPARE(QSettings(u"Nashi"_s, u"NashiDesktop"_s).value(u"language"_s).toString(), u"en"_s);
        QVERIFY(QSettings(u"Nashi"_s, u"NashiDesktop"_s).fileName().startsWith(m_config.path()));

        // Retour au système : la clé disparaît
        QVERIFY(Nashi::writeInterfaceLanguage(QString()));
        QVERIFY(!QSettings(u"Nashi"_s, u"NashiDesktop"_s).contains(u"language"_s));
    }

    void unknown_languages_are_refused()
    {
        QVERIFY(!Nashi::writeInterfaceLanguage(u"xx"_s));
        QCOMPARE(Nashi::interfaceLanguage(), QString());

        // Écrit à la main, ou catalogue retiré depuis : la langue du système
        QSettings(u"Nashi"_s, u"NashiDesktop"_s).setValue(u"language"_s, u"xx"_s);
        QCOMPARE(Nashi::interfaceLanguage(), QString());
    }

    void the_locale_keeps_the_country()
    {
        const QLocale system = QLocale::system();
        QCOMPARE(Nashi::interfaceLocale(QString()), system);
        const QLocale english = Nashi::interfaceLocale(u"en"_s);
        QCOMPARE(english.language(), QLocale::English);
        if (system.language() != QLocale::English && system.territory() != QLocale::AnyTerritory
            && QLocale(QLocale::English, system.territory()).territory() == system.territory())
            QCOMPARE(english.territory(), system.territory());
    }

    void core_announces_and_apps_retranslate()
    {
        auto bus = QDBusConnection::sessionBus();
        if (!bus.isConnected())
            QSKIP("Pas de bus de session (lancer par ctest : dbus-run-session)");

        IntentEngine engine;
        NashiCore core(&engine);
        QTemporaryDir data;
        PermissionStore store(data.filePath(u"permissions.json"_s));
        Permissions permissions(&core, &store);
        CoreService service(&core, &permissions, {});
        QVERIFY(service.publish());

        // Une application Nashi : traductions chargées, QML affiché
        Nashi::loadTranslations(*QCoreApplication::instance(), u"nashi-test"_s);
        QQmlApplicationEngine qml;
        qml.loadData("import QtQuick\nWindow { property string place: qsTranslate(\"FileBrowser\", \"Bureau\") }");
        QCOMPARE(qml.rootObjects().size(), 1);
        QObject *window = qml.rootObjects().constFirst();
        QCOMPARE(window->property("place").toString(), u"Bureau"_s);

        QSignalSpy announced(&service, &CoreService::LanguageChanged);
        QSignalSpy followed(Nashi::LanguageNotifier::instance(), &Nashi::LanguageNotifier::changed);

        // Réglages › Région : par Nashi Core, comme une autre application
        QVERIFY(Nashi::setLanguage(u"en"_s));
        QCOMPARE(announced.size(), 1);
        QCOMPARE(announced.constFirst().constFirst().toString(), u"en"_s);
        QCOMPARE(service.Language(), u"en"_s);
        QVERIFY(followed.wait(3000));
        QCOMPARE(window->property("place").toString(), u"Desktop"_s);
        QCOMPARE(QLocale().language(), QLocale::English);

        // Même langue : rien n'est annoncé
        QVERIFY(Nashi::setLanguage(u"en"_s));
        QCOMPARE(announced.size(), 1);

        // Une langue sans catalogue est refusée, sans rien changer
        QVERIFY(!service.SetLanguage(u"xx"_s));
        QCOMPARE(service.Language(), u"en"_s);

        // Retour en français
        QVERIFY(Nashi::setLanguage(u"fr"_s));
        QVERIFY(followed.wait(3000));
        QCOMPARE(window->property("place").toString(), u"Bureau"_s);
        QCOMPARE(QLocale().language(), QLocale::French);

        // Un programme qui garde sa langue (nashi-install) n'écoute plus
        Nashi::ignoreLanguageChanges(*QCoreApplication::instance());
        QVERIFY(Nashi::setLanguage(u"en"_s));
        QVERIFY(!followed.wait(500));
        QCOMPARE(window->property("place").toString(), u"Bureau"_s);
        QCOMPARE(service.Language(), u"en"_s);
    }

    void airi_learns_the_new_language()
    {
        // Le lexique d'une langue n'est chargé qu'une fois ; une langue
        // sans lexique ne change rien
        IntentEngine engine;
        QCOMPARE(engine.analyze(u"turn the volume up"_s).value(0).kind, u"volume.up"_s);
        engine.loadLanguage(QLocale(QLocale::English));
        engine.loadLanguage(QLocale(QLocale::German));
        const QList<Intent> intents = engine.analyze(u"turn the volume up"_s);
        QCOMPARE(intents.size(), 1);
        QCOMPARE(intents.constFirst().kind, u"volume.up"_s);
    }

private:
    QTemporaryDir m_config;
};

QTEST_MAIN(LanguageTest)
#include "tst_language.moc"
