#pragma once

#include <QDate>
#include <QJsonArray>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>

// Événements de Nashi Calendar, dans un fichier JSON local.
// Chaque événement : id, title, date (aaaa-MM-jj), time (HH:mm ou vide),
// color (#rrggbb), note.
class EventStore : public QObject
{
    Q_OBJECT
    // Change à chaque écriture ou rechargement : les vues s'y abonnent
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)

public:
    explicit EventStore(const QString &path, QObject *parent = nullptr);

    int revision() const { return m_revision; }
    QString error() const { return m_error; }

    // Triés par heure ; « toute la journée » d'abord
    Q_INVOKABLE QVariantList eventsOn(const QString &date) const;
    // Dates ayant des événements, pour un mois « aaaa-MM »
    Q_INVOKABLE QStringList datesInMonth(const QString &month) const;
    // Crée l'événement (id vide) ou le remplace
    Q_INVOKABLE bool save(const QVariantMap &event);
    Q_INVOKABLE bool remove(const QString &id);
    // Événements d'un fichier importé, d'identifiant « série:occurrence ».
    // Ceux d'une série déjà connue sont remplacés (à partir de `from` pour
    // ceux que le fichier n'a plus) ; la couleur choisie ici est gardée
    bool importEvents(const QVariantList &events, const QDate &from);
    Q_INVOKABLE void reload();

signals:
    void changed();

private:
    bool load();
    bool write(const QJsonArray &events);
    void notify();

    QString m_path;
    QString m_error;
    QJsonArray m_events;
    int m_revision = 0;
};
