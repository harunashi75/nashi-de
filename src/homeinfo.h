#pragma once

#include <QDateTime>
#include <QFileSystemWatcher>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

class EventStore;

// Ce que l'accueil du bureau ne trouve pas dans les autres services : le
// prénom du compte, le prochain événement de Nashi Calendar et les
// téléchargements en cours.
class HomeInfo : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString firstName READ firstName CONSTANT)
    // Vide s'il n'y a rien dans les sept jours ; sinon title, date
    // (aaaa-MM-jj), time (HH:mm, vide : toute la journée), days (0 :
    // aujourd'hui) et minutes avant le début (-1 : toute la journée)
    Q_PROPERTY(QVariantMap nextEvent READ nextEvent NOTIFY nextEventChanged)
    // Fichiers partiels qui grossissent : name et bytes reçus. La taille
    // totale n'est pas connue, donc pas de pourcentage.
    Q_PROPERTY(QVariantList downloads READ downloads NOTIFY downloadsChanged)
    Q_PROPERTY(QString downloadsFolder READ downloadsFolder CONSTANT)
    // Ce qui reste de la journée, dans l'ordre : title et time (HH:mm,
    // vide : toute la journée)
    Q_PROPERTY(QVariantList todayEvents READ todayEvents NOTIFY nextEventChanged)

public:
    HomeInfo(const QString &eventsPath, const QString &downloadsFolder, QObject *parent = nullptr);

    QString firstName() const;
    QVariantMap nextEvent() const { return m_nextEvent; }

    QVariantList downloads() const { return m_downloads; }
    QVariantList todayEvents() const { return m_todayEvents; }
    QString downloadsFolder() const { return m_downloadsFolder; }
    // Le fichier d'événements de Nashi Calendar (Core y ajoute des rendez-vous)
    EventStore *events() const { return m_events; }

    void refresh(const QDateTime &now);
    void scanDownloads(const QDateTime &now);

    // Nom lisible d'un fichier partiel (.part de Firefox, .crdownload de
    // Chromium) ; vide si ce n'en est pas un
    static QString downloadName(const QString &fileName);

    // Prénom d'après le nom complet du compte, sinon l'identifiant
    static QString firstNameFrom(const QString &fullName, const QString &login);

signals:
    void nextEventChanged();
    void downloadsChanged();
    // Un fichier partiel a disparu et le fichier fini est là
    void downloadFinished(const QString &name);

private:
    EventStore *m_events;
    QTimer m_timer;
    QVariantMap m_nextEvent;
    QString m_downloadsFolder;
    QFileSystemWatcher m_folderWatcher;
    QTimer m_downloadTimer;
    QVariantList m_downloads;
    QVariantList m_todayEvents;
};
