// La météo : ce qu'on demande, quand, et ce qu'on en garde. Aucun réseau.

#include "citysearch.h"
#include "sun.h"
#include "weather.h"

#include <QSignalSpy>
#include <QTest>
#include <QUrlQuery>

using namespace Qt::StringLiterals;

class TestWeather : public QObject
{
    Q_OBJECT

    static QByteArray answer(double degrees, int code)
    {
        return QStringLiteral(R"({"current":{"temperature_2m":%1,"weather_code":%2}})").arg(degrees).arg(code).toUtf8();
    }

private slots:
    void codesBecomeKinds()
    {
        const QList<std::pair<int, QString>> known {
            { 0, u"clear"_s }, { 1, u"clear"_s }, { 2, u"veil"_s }, { 3, u"clouds"_s }, { 45, u"fog"_s },
            { 55, u"rain"_s }, { 67, u"rain"_s }, { 75, u"snow"_s }, { 81, u"rain"_s }, { 86, u"snow"_s }, { 95, u"storm"_s },
        };
        for (const auto &[code, kind] : known)
            QCOMPARE(Weather::kindOf(code), kind);
    }

    void onlyARoundedPlaceLeaves()
    {
        const QUrl url = Weather::forecastUrl(48.85341, 2.3488);
        QCOMPARE(url.scheme(), u"https"_s);
        QCOMPARE(QUrlQuery(url).queryItemValue(u"latitude"_s), u"48.9"_s);
        QCOMPARE(QUrlQuery(url).queryItemValue(u"longitude"_s), u"2.3"_s);
    }

    void asksOnlyWithACity()
    {
        Weather weather;
        int asked = 0;
        QByteArray data = answer(-3.6, 73);
        bool ok = true;
        weather.setFetch([&](const QUrl &, const std::function<void(bool, const QByteArray &)> &done) {
            ++asked;
            done(ok, data);
        });
        const QDateTime now = QDateTime::currentDateTimeUtc();
        weather.check(now);
        QCOMPARE(asked, 0);
        QVERIFY(!weather.known());

        weather.setPlace(true, 48.9, 2.3);
        QCOMPARE(asked, 1);
        QCOMPARE(weather.kind(), u"snow"_s);
        QCOMPARE(weather.temperature(), -4);
        // L'autre unité se dit tout de suite, sans redemander
        QSignalSpy changed(&weather, &Weather::changed);
        weather.setFahrenheit(true);
        QCOMPARE(weather.temperature(), 26);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(asked, 1);
        weather.setFahrenheit(false);

        weather.check(now.addSecs(600));
        QCOMPARE(asked, 1);
        // Le quart d'heure passé, le temps a changé
        data = answer(7, 61);
        weather.check(now.addSecs(1000));
        QCOMPARE(asked, 2);
        QCOMPARE(weather.temperature(), 7);
        QCOMPARE(weather.kind(), u"rain"_s);
        // Plus de réponse : on redemande, on garde un moment, puis on se tait
        ok = false;
        weather.check(now.addSecs(2000));
        QCOMPARE(asked, 3);
        QVERIFY(weather.known());
        weather.check(now.addSecs(2030));
        QCOMPARE(asked, 3);
        weather.check(now.addSecs(4 * 3600));
        QVERIFY(!weather.known());

        weather.setPlace(false, 0, 0);
        const int before = asked;
        weather.check(now.addDays(1));
        QCOMPARE(asked, before);
    }

    void aLateAnswerForAnotherCityIsIgnored()
    {
        Weather weather;
        QList<std::function<void(bool, const QByteArray &)>> waiting;
        weather.setFetch([&](const QUrl &, std::function<void(bool, const QByteArray &)> done) {
            waiting.append(std::move(done));
        });
        weather.setPlace(true, 10, 10);
        weather.setPlace(true, 60, 20);
        waiting.at(0)(true, answer(30, 0));
        QVERIFY(!weather.known());
        waiting.at(1)(true, answer(2, 3));
        QCOMPARE(weather.temperature(), 2);
        // Une réponse abîmée ne change rien
        weather.check(QDateTime::currentDateTimeUtc().addSecs(2000));
        waiting.at(2)(true, "<html>");
        QCOMPARE(weather.kind(), u"clouds"_s);
    }

    void citiesAreRead()
    {
        const auto cities = CitySearch::read(R"({"results":[
            {"name":"Paris","latitude":48.85,"longitude":2.35,"admin1":"Île-de-France","country":"France"},
            {"name":"Sans position"}]})");
        QCOMPARE(cities.size(), 1);
        QCOMPARE(cities.first().toMap().value(u"region"_s).toString(), u"Île-de-France, France"_s);
        QVERIFY(CitySearch::read("{}").isEmpty());
        const QUrl url = CitySearch::searchUrl(u"Saint-Jean & co+"_s, u"fr"_s);
        QCOMPARE(QUrlQuery(url).queryItemValue(u"name"_s, QUrl::FullyDecoded), u"Saint-Jean & co+"_s);
        QVERIFY(url.toEncoded().contains("%2B"));
    }

    void theSunRisesAndSets()
    {
        const auto at = [](int month, int day, int hour, int minute, double latitude, double longitude) {
            return NashiSun::at(QDateTime(QDate(2026, month, day), QTime(hour, minute), QTimeZone::utc()), latitude, longitude);
        };
        // Paris, 21 juin 2026 : lever à 3 h 47 UTC, coucher à 19 h 58 UTC
        QVERIFY(!at(6, 21, 3, 40, 48.85, 2.35).up);
        QVERIFY(at(6, 21, 3, 54, 48.85, 2.35).up);
        QVERIFY(at(6, 21, 19, 51, 48.85, 2.35).up);
        QVERIFY(!at(6, 21, 20, 5, 48.85, 2.35).up);
        QVERIFY(std::abs(at(6, 21, 11, 52, 48.85, 2.35).height - 64.6) < 0.5);
        QVERIFY(std::abs(at(6, 21, 11, 52, 48.85, 2.35).progress - 0.5) < 0.02);
        // Tokyo à midi, quand il fait nuit à Paris
        QVERIFY(at(12, 25, 3, 0, 35.68, 139.69).up);
        QVERIFY(!at(12, 25, 3, 0, 48.85, 2.35).up);
        // Nuit et jour polaires : pas de valeur folle
        for (const auto &sun : { at(12, 21, 12, 0, 80, 0), at(6, 21, 0, 0, 80, 0) })
            QVERIFY(sun.progress >= 0 && sun.progress <= 1);
        QVERIFY(!at(12, 21, 12, 0, 80, 0).up);
        QVERIFY(at(6, 21, 0, 0, 80, 0).up);
    }

    void withoutACityTheHoursDecide()
    {
        QVERIFY(!NashiSun::byHours(QTime(6, 59), 7, 19).up);
        QVERIFY(NashiSun::byHours(QTime(7, 0), 7, 19).up);
        QCOMPARE(NashiSun::byHours(QTime(13, 0), 7, 19).progress, 0.5);
        QVERIFY(!NashiSun::byHours(QTime(19, 0), 7, 19).up);
        QCOMPARE(NashiSun::byHours(QTime(1, 0), 7, 19).progress, 0.5);
        QVERIFY(!NashiSun::byHours(QTime(12, 0), 8, 8).up);
    }
};

QTEST_GUILESS_MAIN(TestWeather)
#include "tst_weather.moc"
