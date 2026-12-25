#include "weather.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrlQuery>

#include <cmath>

using namespace Qt::StringLiterals;

namespace {
constexpr int RefreshSeconds = 30 * 60;
// Pas de réseau, ou pas encore au démarrage
constexpr int RetrySeconds = 2 * 60;
// Au-delà, mieux vaut ne rien dire
constexpr int StaleSeconds = 3 * 3600;
}

Weather::Weather(QObject *parent)
    : QObject(parent)
{
    m_fetch = [this](const QUrl &url, std::function<void(bool, const QByteArray &)> done) {
        if (!m_network) {
            m_network = new QNetworkAccessManager(this);
            m_network->setTransferTimeout(20000);
        }
        QNetworkRequest request(url);
        request.setHeader(QNetworkRequest::UserAgentHeader, u"nashi-desktop"_s);
        QNetworkReply *reply = m_network->get(request);
        connect(reply, &QNetworkReply::finished, this, [reply, done = std::move(done)] {
            reply->deleteLater();
            done(reply->error() == QNetworkReply::NoError, reply->readAll());
        });
    };
    // Chaque minute, à l'heure du système : juste aussi après une veille
    m_timer.setInterval(60000);
    connect(&m_timer, &QTimer::timeout, this, [this] { check(QDateTime::currentDateTimeUtc()); });
}

void Weather::setPlace(bool placed, double latitude, double longitude)
{
    if (placed == m_placed && latitude == m_latitude && longitude == m_longitude)
        return;
    m_placed = placed;
    m_latitude = latitude;
    m_longitude = longitude;
    ++m_question;
    m_next = {};
    forget();
    if (!placed) {
        m_timer.stop();
        return;
    }
    m_timer.start();
    check(QDateTime::currentDateTimeUtc());
}

void Weather::check(const QDateTime &now)
{
    if (!m_placed)
        return;
    if (known() && m_heard.secsTo(now) > StaleSeconds)
        forget();
    // Une horloge reculée ne doit pas faire attendre des heures
    if (!m_next.isValid() || now >= m_next || now.secsTo(m_next) > RefreshSeconds)
        ask(now);
}

void Weather::ask(const QDateTime &now)
{
    m_next = now.addSecs(RetrySeconds);
    const bool fahrenheit = QLocale().measurementSystem() == QLocale::ImperialUSSystem;
    m_fetch(forecastUrl(m_latitude, m_longitude, fahrenheit),
        [this, now, question = m_question](bool ok, const QByteArray &data) {
            if (question == m_question)
                read(ok, data, now);
        });
}

void Weather::read(bool ok, const QByteArray &data, const QDateTime &asked)
{
    const QJsonObject current = QJsonDocument::fromJson(data).object().value("current"_L1).toObject();
    const QJsonValue code = current.value("weather_code"_L1), temperature = current.value("temperature_2m"_L1);
    if (!ok || !code.isDouble() || !temperature.isDouble())
        return;
    m_heard = asked;
    m_next = asked.addSecs(RefreshSeconds);
    const QString kind = kindOf(code.toInt());
    const int degrees = int(std::lround(temperature.toDouble()));
    if (kind == m_kind && degrees == m_temperature)
        return;
    m_kind = kind;
    m_temperature = degrees;
    emit changed();
}

void Weather::forget()
{
    if (!known())
        return;
    m_kind.clear();
    emit changed();
}

QUrl Weather::forecastUrl(double latitude, double longitude, bool fahrenheit)
{
    // Un chiffre après la virgule, une dizaine de kilomètres : assez pour le
    // temps qu'il fait, et le service n'en sait pas plus
    QUrlQuery query {
        { u"latitude"_s, QString::number(latitude, 'f', 1) },
        { u"longitude"_s, QString::number(longitude, 'f', 1) },
        { u"current"_s, u"temperature_2m,weather_code"_s },
    };
    if (fahrenheit)
        query.addQueryItem(u"temperature_unit"_s, u"fahrenheit"_s);
    QUrl url(u"https://api.open-meteo.com/v1/forecast"_s);
    url.setQuery(query);
    return url;
}

QString Weather::kindOf(int code)
{
    if (code <= 1)
        return u"clear"_s;
    if (code == 2)
        return u"veil"_s;
    if (code == 45 || code == 48)
        return u"fog"_s;
    if ((code >= 71 && code <= 77) || code == 85 || code == 86)
        return u"snow"_s;
    if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82))
        return u"rain"_s;
    if (code >= 95)
        return u"storm"_s;
    return u"clouds"_s;
}
