#include "citysearch.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrlQuery>

#include <utility>

using namespace Qt::StringLiterals;

CitySearch::CitySearch(QObject *parent)
    : QObject(parent)
{
}

QUrl CitySearch::searchUrl(const QString &name, const QString &language)
{
    QUrl url(u"https://geocoding-api.open-meteo.com/v1/search"_s);
    QUrlQuery query;
    // « + » voudrait dire une espace
    query.addQueryItem(u"name"_s, QString::fromLatin1(QUrl::toPercentEncoding(name)));
    query.addQueryItem(u"count"_s, u"6"_s);
    query.addQueryItem(u"language"_s, language);
    url.setQuery(query);
    return url;
}

QVariantList CitySearch::read(const QByteArray &data)
{
    QVariantList cities;
    const QJsonArray found = QJsonDocument::fromJson(data).object().value("results"_L1).toArray();
    for (const QJsonValue &value : found) {
        const QJsonObject city = value.toObject();
        const QString name = city.value("name"_L1).toString();
        if (name.isEmpty() || !city.value("latitude"_L1).isDouble() || !city.value("longitude"_L1).isDouble())
            continue;
        QStringList region { city.value("admin1"_L1).toString(), city.value("country"_L1).toString() };
        region.removeAll(QString());
        cities.append(QVariantMap {
            { u"name"_s, name },
            { u"region"_s, region.join(u", "_s) },
            { u"latitude"_s, city.value("latitude"_L1).toDouble() },
            { u"longitude"_s, city.value("longitude"_L1).toDouble() },
        });
    }
    return cities;
}

void CitySearch::drop()
{
    if (QNetworkReply *reply = std::exchange(m_reply, nullptr)) {
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }
}

void CitySearch::clear()
{
    drop();
    m_results.clear();
    m_message.clear();
    emit changed();
}

void CitySearch::search(const QString &name)
{
    clear();
    const QString wanted = name.trimmed();
    if (wanted.isEmpty())
        return;
    if (!m_network) {
        m_network = new QNetworkAccessManager(this);
        m_network->setTransferTimeout(20000);
    }
    QNetworkRequest request(searchUrl(wanted, QLocale().name().section(u'_', 0, 0)));
    request.setHeader(QNetworkRequest::UserAgentHeader, u"nashi-settings"_s);
    m_reply = m_network->get(request);
    connect(m_reply, &QNetworkReply::finished, this, [this, wanted] {
        QNetworkReply *reply = std::exchange(m_reply, nullptr);
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            m_message = tr("Le service météo ne répond pas. Vérifie la connexion, puis réessaie.");
        } else {
            m_results = read(reply->readAll());
            if (m_results.isEmpty())
                m_message = tr("Aucune ville ne s’appelle « %1 ».").arg(wanted);
        }
        emit changed();
    });
    emit changed();
}
