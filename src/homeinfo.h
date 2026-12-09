#pragma once

#include <QDateTime>
#include <QObject>
#include <QTimer>
#include <QVariantMap>

class EventStore;

// Ce que l'accueil du bureau ne trouve pas dans les autres services : le
// prénom du compte et le prochain événement de Nashi Calendar.
class HomeInfo : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString firstName READ firstName CONSTANT)
    // Vide s'il n'y a rien dans les sept jours ; sinon title, date
    // (aaaa-MM-jj), time (HH:mm, vide : toute la journée), days (0 :
    // aujourd'hui) et minutes avant le début (-1 : toute la journée)
    Q_PROPERTY(QVariantMap nextEvent READ nextEvent NOTIFY nextEventChanged)

public:
    explicit HomeInfo(const QString &eventsPath, QObject *parent = nullptr);

    QString firstName() const;
    QVariantMap nextEvent() const { return m_nextEvent; }

    void refresh(const QDateTime &now);

    // Prénom d'après le nom complet du compte, sinon l'identifiant
    static QString firstNameFrom(const QString &fullName, const QString &login);

signals:
    void nextEventChanged();

private:
    EventStore *m_events;
    QTimer m_timer;
    QVariantMap m_nextEvent;
};
