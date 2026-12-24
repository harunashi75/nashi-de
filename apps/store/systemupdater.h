#pragma once

#include "storelogic.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>

// La mise à jour du système, sans terminal : nashi-store-update la confie à
// systemd, et on suit son journal. Elle continue sans nous ; un Store relancé
// la retrouve (resume).
class SystemUpdater : public QObject
{
    Q_OBJECT

public:
    // Pour les tests : d'autres programmes et d'autres fichiers
    struct Programs {
        // Demande le mot de passe et lance le service
        QStringList start;
        // Réussit tant que le service tourne
        QStringList active;
        QString log;
        // Le créer arrête un téléchargement
        QString stop;
    };

    explicit SystemUpdater(QObject *parent = nullptr);

    void setPrograms(const Programs &programs) { m_programs = programs; }
    bool available() const;
    // La question du mot de passe est à l'écran
    bool asking() const { return m_asking; }
    // Demandée ou en cours
    bool running() const { return m_asking || m_following; }
    bool stoppable() const;
    bool stopping() const { return m_stopping; }
    const StoreLogic::UpdateProgress &progress() const { return m_progress; }

    bool start();
    void stop();
    // Une mise à jour lancée par un Store précédent
    void resume();

signals:
    void changed();
    // cancelled : mot de passe annulé, ou téléchargement arrêté
    void finished(bool ok, bool cancelled, const QString &error);

private:
    void follow();
    void read();
    void askAlive();
    void end(bool ok, bool cancelled, const QString &error);

    Programs m_programs;
    StoreLogic::UpdateProgress m_progress;
    QTimer m_poll;
    qint64 m_offset = 0;
    QByteArray m_partial;
    int m_quiet = 0;
    bool m_asking = false;
    bool m_following = false;
    bool m_stopping = false;
    bool m_checkingAlive = false;
};
