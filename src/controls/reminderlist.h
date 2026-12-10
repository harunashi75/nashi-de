#pragma once

#include "reminders.h"

#include <QObject>
#include <QTimer>
#include <QVariantList>

// Les rappels notés par Airi, côté bureau : annoncés à l'heure dite et
// listés dans Pulse
class ReminderList : public QObject
{
    Q_OBJECT
    // Du plus proche au plus lointain : { text, time, stamp }
    Q_PROPERTY(QVariantList upcoming READ upcoming NOTIFY changed)

public:
    explicit ReminderList(const QString &directory, QObject *parent = nullptr);

    QVariantList upcoming() const { return m_upcoming; }

    // Surveille l'heure : seulement dans une session Nashi
    void start();

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void cancel(const QString &text, qint64 stamp);

signals:
    void changed();
    void due(const QString &text);

private:
    void check();

    Reminders m_reminders;
    // L'heure est comparée à intervalles réguliers : une minuterie
    // longue ne compterait pas la veille
    QTimer m_timer;
    QVariantList m_upcoming;
};
