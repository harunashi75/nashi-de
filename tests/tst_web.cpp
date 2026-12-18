// Nashi Web : adresses, noms de sites et capacités Web de Nashi Core.

#include "intentengine.h"
#include "nashicore.h"
#include "webcapabilities.h"
#include "weblogic.h"

#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace Core;

class TestWeb : public QObject
{
    Q_OBJECT

    IntentEngine m_engine;

    QTemporaryDir m_config;

private slots:
    // Les réglages vont dans un dossier jetable, jamais dans ceux de l'utilisateur
    void initTestCase()
    {
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, m_config.path());
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_config.path());
    }

    void searchEngineDefaultsToTheFirst()
    {
        QCOMPARE(WebLogic::searchEngine(), u"duckduckgo"_s);
        QVERIFY(WebLogic::keepLogins());
        QVERIFY(WebLogic::searchUrl(u"chat"_s).toString().startsWith(u"https://duckduckgo.com/"_s));
    }

    void searchEngineIsChosenAndRemembered()
    {
        WebLogic::setSearchEngine(u"qwant"_s);
        QCOMPARE(WebLogic::searchEngine(), u"qwant"_s);
        QCOMPARE(QString::fromLatin1(WebLogic::searchUrl(u"un chat"_s).toEncoded()), u"https://www.qwant.com/?q=un%20chat"_s);
        // Un identifiant inconnu ne change rien
        WebLogic::setSearchEngine(u"inconnu"_s);
        QCOMPARE(WebLogic::searchEngine(), u"qwant"_s);
        // Une valeur abîmée dans le fichier retombe sur le défaut
        QSettings(u"Nashi"_s, u"NashiWeb"_s).setValue(u"search/engine"_s, u"???"_s);
        QCOMPARE(WebLogic::searchEngine(), u"duckduckgo"_s);
        WebLogic::setSearchEngine(u"duckduckgo"_s);
    }

    void everyEngineTakesTheSearch()
    {
        for (const auto &engine : WebLogic::searchEngines()) {
            QVERIFY2(engine.url.contains(u"%1"_s), qPrintable(engine.id));
            QVERIFY(WebLogic::searchUrl(u"a"_s, engine.id).isValid());
        }
    }

    void keepLoginsIsRemembered()
    {
        WebLogic::setKeepLogins(false);
        QVERIFY(!WebLogic::keepLogins());
        WebLogic::setKeepLogins(true);
        QVERIFY(WebLogic::keepLogins());
    }

    void addresses_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("expected");
        QTest::newRow("https") << u"https://exemple.org/a?b=1"_s << u"https://exemple.org/a?b=1"_s;
        QTest::newRow("www") << u"www.exemple.org"_s << u"https://www.exemple.org"_s;
        QTest::newRow("domaine") << u"exemple.fr/chemin"_s << u"https://exemple.fr/chemin"_s;
        QTest::newRow("port") << u"exemple.dev:8080"_s << u"https://exemple.dev:8080"_s;
        QTest::newRow("fichier") << u"notes.txt"_s << QString();
        QTest::newRow("mot") << u"bonjour"_s << QString();
        QTest::newRow("espaces") << u"exemple.org et plus"_s << QString();
        QTest::newRow("file") << u"file:///etc/passwd"_s << QString();
        QTest::newRow("javascript") << u"javascript:alert(1)"_s << QString();
        QTest::newRow("sans hôte") << u"https://"_s << QString();
    }
    void addresses()
    {
        QFETCH(QString, text);
        QFETCH(QString, expected);
        const QUrl url = WebLogic::addressFrom(text);
        QCOMPARE(url.isValid() ? url.toString() : QString(), expected);
    }

    void sites_are_known_by_name()
    {
        QCOMPARE(WebLogic::knownSite(u"YouTube"_s).host(), u"www.youtube.com"_s);
        QCOMPARE(WebLogic::knownSite(u"Wikipédia"_s).host(), u"fr.wikipedia.org"_s);
        QCOMPARE(WebLogic::knownSite(u"OMG Ubuntu"_s).host(), u"www.omgubuntu.co.uk"_s);
        QCOMPARE(WebLogic::knownSite(u"le site YouTube"_s).host(), u"www.youtube.com"_s);
        QVERIFY(!WebLogic::knownSite(u"firefox"_s).isValid());
        QVERIFY(WebLogic::resolve(u"exemple.org"_s).isValid());
        QVERIFY(!WebLogic::resolve(u"quelque chose"_s).isValid());
    }

    void searches_are_encoded()
    {
        const QUrl url = WebLogic::searchUrl(u"  Qt 6 & plus  "_s);
        QCOMPARE(url.host(), u"duckduckgo.com"_s);
        QCOMPARE(url.query(QUrl::FullyEncoded), u"q=Qt%206%20%26%20plus"_s);
    }

    void only_http_opens()
    {
        QVERIFY(WebLogic::isOpenable(QUrl(u"https://a.org"_s)));
        QVERIFY(WebLogic::isOpenable(QUrl(u"http://a.org"_s)));
        QVERIFY(!WebLogic::isOpenable(QUrl(u"file:///etc/passwd"_s)));
        QVERIFY(!WebLogic::isOpenable(QUrl(u"data:text/html,x"_s)));
        QVERIFY(!WebLogic::isOpenable(QUrl(u"javascript:alert(1)"_s)));
    }

    void pages_match_by_title_or_host()
    {
        const QUrl url(u"https://www.youtube.com/watch?v=1"_s);
        QVERIFY(WebLogic::pageMatches(u"Une vidéo - YouTube"_s, url, u"youtube"_s));
        QVERIFY(WebLogic::pageMatches(u"Accueil"_s, url, u"YouTube"_s));
        QVERIFY(WebLogic::pageMatches(u"Une Vidéo"_s, QUrl(u"https://a.org"_s), u"vidéo"_s));
        QVERIFY(WebLogic::pageMatches(u"x"_s, QUrl(u"https://www.omgubuntu.co.uk"_s), u"omg ubuntu"_s));
        QVERIFY(!WebLogic::pageMatches(u"Wikipédia"_s, QUrl(u"https://fr.wikipedia.org"_s), u"youtube"_s));
        QVERIFY(!WebLogic::pageMatches(u"x"_s, url, QString()));
    }

    void opening_and_navigating_go_through_the_gateway()
    {
        QStringList posted;
        QStringList called;
        bool running = true;
        QVariantList pages { QVariantMap { { u"title"_s, u"YouTube"_s }, { u"url"_s, u"https://www.youtube.com/"_s } } };
        WebCapabilities::Gateway gateway;
        gateway.post = [&posted](const QString &method, const QString &argument) { posted.append(method + u':' + argument); };
        gateway.call = [&](const QString &method, const QString &target) -> std::optional<bool> {
            called.append(method + u':' + target);
            if (!running)
                return std::nullopt;
            return target.isEmpty() || target.toLower() == u"youtube"_s;
        };
        gateway.pages = [&pages] { return pages; };

        NashiCore core(&m_engine);
        WebCapabilities web(gateway);
        web.registerIn(core);

        QVERIFY(core.run({ u"web.open"_s, u"YouTube"_s }).opened);
        QVERIFY(core.run({ u"web.open"_s, u"exemple.org"_s }).opened);
        QVERIFY(core.run({ u"web.open"_s, u"quelque chose"_s }).failed);
        QVERIFY(core.run({ u"web.search"_s, u"Qt 6"_s }).opened);
        QVERIFY(core.run({ u"web.search"_s, u"  "_s }).failed);
        QCOMPARE(posted, (QStringList { u"Open:https://www.youtube.com"_s, u"Open:https://exemple.org"_s,
                                         u"Search:Qt 6"_s }));

        QVERIFY(!core.run({ u"web.back"_s, {} }).failed);
        QVERIFY(!core.run({ u"web.reload"_s, u"youtube"_s }).failed);
        QVERIFY(core.run({ u"web.close"_s, u"wikipedia"_s }).failed);
        QCOMPARE(called, (QStringList { u"Back:"_s, u"Reload:youtube"_s, u"Close:wikipedia"_s }));
        running = false;
        QVERIFY(core.run({ u"web.reload"_s, {} }).message.contains(u"Aucune page"_s));

        // Ouvrir un site se défait en le fermant
        core.run({ u"web.open"_s, u"YouTube"_s });
        running = true;
        QVERIFY(!core.undo().failed);
        QCOMPARE(called.last(), u"Close:YouTube"_s);

        // La liste des pages
        const QVariantList rows = core.answers(u"web.list"_s);
        QCOMPARE(rows.size(), 1);
        QCOMPARE(rows.first().toMap().value(u"value"_s).toString(), u"YouTube"_s);
        pages.clear();
        QVERIFY(core.answers(u"web.list"_s).first().toMap().value(u"kind"_s).toString().isEmpty());
    }

    void a_site_is_not_an_application()
    {
        QStringList posted;
        WebCapabilities::Gateway gateway;
        gateway.post = [&posted](const QString &method, const QString &argument) { posted.append(method + u':' + argument); };
        gateway.call = [](const QString &, const QString &target) -> std::optional<bool> { return target == u"youtube"_s; };
        gateway.pages = [] { return QVariantList(); };

        NashiCore core(&m_engine);
        // Une capacité d'applications qui ne trouve rien
        Capability apps;
        apps.id = u"system.apps"_s;
        apps.kinds = { u"app.open"_s, u"app.close"_s };
        apps.run = [](const Intent &) {
            ActionResult result { u"introuvable"_s };
            result.failed = true;
            return result;
        };
        core.add(apps);
        WebCapabilities web(gateway);
        web.registerIn(core);

        const ActionResult opened = core.run({ u"app.open"_s, u"YouTube"_s });
        QVERIFY(!opened.failed);
        QCOMPARE(posted, QStringList { u"Open:https://www.youtube.com"_s });
        // Ni application ni site connu : l'échec d'origine reste
        QVERIFY(core.run({ u"app.open"_s, u"blabla"_s }).failed);
        // Une page ouverte se ferme comme une application
        QVERIFY(!core.run({ u"app.close"_s, u"youtube"_s }).failed);
        QVERIFY(core.run({ u"app.close"_s, u"autre"_s }).failed);
    }

    void the_bar_proposes_sites_and_searches()
    {
        NashiCore core(&m_engine);
        WebCapabilities web;
        web.registerIn(core);
        QCOMPARE(core.suggestions(u"youtube"_s).size(), 1);
        QCOMPARE(core.suggestions(u"exemple.org"_s).size(), 1);
        QVERIFY(core.suggestions(u"firefox"_s).isEmpty());
        QCOMPARE(core.suggestions(u"Actualités Linux"_s, true).size(), 1);
        QVERIFY(core.suggestions(u"ab"_s, true).isEmpty());
        QCOMPARE(core.suggestions(u"Actualités Linux"_s, true).first().toMap().value(u"kind"_s).toString(),
                 u"web.search"_s);
    }

    void phrases_become_web_requests_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("expected");
        QTest::newRow("site") << u"ouvre le site YouTube"_s << u"web.open:YouTube"_s;
        QTest::newRow("adresse") << u"ouvre exemple.org"_s << u"web.open:exemple.org"_s;
        QTest::newRow("https") << u"ouvre https://exemple.org/a"_s << u"web.open:https://exemple.org/a"_s;
        QTest::newRow("recherche") << u"Recherche Qt 6"_s << u"web.search:Qt 6"_s;
        QTest::newRow("recherche sur le web") << u"cherche les actualités Linux sur le web"_s
            << u"web.search:les actualités Linux"_s;
        QTest::newRow("précédente") << u"Page précédente"_s << u"web.back:"_s;
        QTest::newRow("suivante") << u"page suivante"_s << u"web.forward:"_s;
        QTest::newRow("actualiser") << u"Actualise YouTube"_s << u"web.reload:YouTube"_s;
        QTest::newRow("actualiser la page") << u"actualise la page"_s << u"web.reload:"_s;
        QTest::newRow("fermer la page") << u"ferme la page"_s << u"web.close:"_s;
        QTest::newRow("pages") << u"montre mes pages"_s << u"web.list:"_s;
        QTest::newRow("un fichier reste un fichier") << u"ouvre notes.txt"_s << u"file.open:notes.txt"_s;
        QTest::newRow("trouve reste local") << u"trouve mes photos"_s << u"files.find:photos"_s;
    }
    void phrases_become_web_requests()
    {
        QFETCH(QString, text);
        QFETCH(QString, expected);
        QStringList result;
        for (const Intent &intent : m_engine.analyze(text))
            result.append(intent.kind + u':' + intent.value);
        QCOMPARE(result.join(u' '), expected);
    }
};

QTEST_GUILESS_MAIN(TestWeb)
#include "tst_web.moc"
