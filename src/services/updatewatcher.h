#pragma once

#include <QObject>
#include <QProcess>
#include <QTimer>

// Mises à jour en attente, pour le résumé de Pulse. Interroge
// `checkupdates` (pacman-contrib, base de données temporaire : rien n'est
// modifié) quelques minutes après le démarrage, puis toutes les six heures.
// Sans `checkupdates`, ne fait rien : `count` reste à -1.
class UpdateWatcher : public QObject
{
    Q_OBJECT
    // -1 : pas encore vérifié, ou impossible
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    // `program` vide : cherche checkupdates dans le PATH
    explicit UpdateWatcher(QObject *parent = nullptr, const QString &program = {});

    int count() const { return m_count; }

    // Premier passage dans `delay` ms, puis toutes les `interval` ms
    void start(int delay = 3 * 60 * 1000, int interval = 6 * 60 * 60 * 1000);
    Q_INVOKABLE void check();

    // Paquets listés par checkupdates (une ligne : « nom ancienne -> nouvelle »)
    static int countPackages(const QByteArray &output);
    // Code 0 : liste ; code 2 : rien à mettre à jour ; autre : échec (-1)
    static int countFrom(int exitCode, const QByteArray &output);

signals:
    void countChanged();

private:
    QString m_program;
    QTimer m_timer;
    QProcess m_process;
    int m_count = -1;
};
