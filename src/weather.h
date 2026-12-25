#pragma once

#include <QDateTime>
#include <QObject>
#include <QTimer>
#include <QUrl>

#include <functional>

class QNetworkAccessManager;

// Le temps qu'il fait dans la ville choisie (Réglages › Apparence), demandé à
// Open-Meteo. Sans ville, rien n'est demandé et rien n'est su.
class Weather : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool known READ known NOTIFY changed)
    // « clear », « veil », « clouds », « rain », « snow », « storm » ou « fog » ;
    // vide si on ne sait pas
    Q_PROPERTY(QString kind READ kind NOTIFY changed)
    Q_PROPERTY(int temperature READ temperature NOTIFY changed)

public:
    using Fetch = std::function<void(const QUrl &, std::function<void(bool, const QByteArray &)>)>;

    explicit Weather(QObject *parent = nullptr);

    bool known() const { return !m_kind.isEmpty(); }
    QString kind() const { return m_kind; }
    int temperature() const;

    // La température se dit en Fahrenheit ; convertie ici, sans redemander
    void setFahrenheit(bool fahrenheit);

    // Une autre ville, ou aucune
    void setPlace(bool placed, double latitude, double longitude);
    // À l'heure donnée, faut-il redemander ? (chaque minute)
    void check(const QDateTime &now);

    void setFetch(Fetch fetch) { m_fetch = std::move(fetch); }

    static QUrl forecastUrl(double latitude, double longitude);
    // Code météo de l'OMM (WMO 4677), tel que le donne Open-Meteo
    static QString kindOf(int code);

signals:
    void changed();

private:
    void ask(const QDateTime &now);
    void read(bool ok, const QByteArray &data, const QDateTime &asked);
    void forget();

    Fetch m_fetch;
    QNetworkAccessManager *m_network = nullptr;
    QTimer m_timer;
    bool m_placed = false;
    double m_latitude = 0;
    double m_longitude = 0;
    // La ville a changé pendant la demande : la réponse ne compte plus
    int m_question = 0;
    QDateTime m_next;
    QDateTime m_heard;
    QString m_kind;
    double m_celsius = 0;
    bool m_fahrenheit = false;
};
