#pragma once

#include "eventstore.h"

#include <QDate>
#include <QObject>
#include <QUrl>
#include <QVariantMap>

// Import d'un fichier .ics, lu par KCalendarCore (répétitions, exceptions,
// fuseaux horaires). L'agenda ne sait pas répéter : chaque occurrence devient
// un événement, d'un an en arrière à deux ans en avant. L'identifiant vient
// de celui du fichier : importer deux fois met à jour sans doubler.
class IcsImport : public QObject
{
    Q_OBJECT

public:
    explicit IcsImport(EventStore *store, QObject *parent = nullptr);

    // Lit sans rien écrire : { error, count, first (date) }
    Q_INVOKABLE QVariantMap read(const QUrl &url, const QDate &today = QDate::currentDate());
    // Ajoute ce que read() a trouvé
    Q_INVOKABLE bool apply();

private:
    EventStore *m_store;
    QVariantList m_events;
};
