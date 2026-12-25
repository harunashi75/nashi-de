#pragma once

#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QNetworkAccessManager;
class QNetworkReply;

// Trouver une ville par son nom (Open-Meteo), pour la météo et le soleil du
// bureau. Ne demande que ce que l'utilisateur valide.
class CitySearch : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // name, region, latitude, longitude
    Q_PROPERTY(QVariantList results READ results NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    // Rien trouvé, ou pas de réponse : à dire tel quel
    Q_PROPERTY(QString message READ message NOTIFY changed)

public:
    explicit CitySearch(QObject *parent = nullptr);

    QVariantList results() const { return m_results; }
    bool busy() const { return m_reply != nullptr; }
    QString message() const { return m_message; }

    Q_INVOKABLE void search(const QString &name);
    Q_INVOKABLE void clear();

    static QUrl searchUrl(const QString &name, const QString &language);
    static QVariantList read(const QByteArray &data);

signals:
    void changed();

private:
    void drop();

    QNetworkAccessManager *m_network = nullptr;
    QNetworkReply *m_reply = nullptr;
    QVariantList m_results;
    QString m_message;
};
