#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>

#include <optional>

class QQuickWebEngineDownloadRequest;

// Les téléchargements de Nashi Web : on les accepte dans « directory » et on
// les montre par des notifications. Une au départ, remplacée à la fin par
// « terminé » (Ouvrir, Afficher dans le dossier) ou « échoué ».
class Downloads : public QObject
{
    Q_OBJECT

public:
    explicit Downloads(const QString &directory, QObject *parent = nullptr);

    void add(QQuickWebEngineDownloadRequest *download);
    // En cours : le service ne doit pas s'arrêter avant la fin
    int active() const { return m_active; }

signals:
    void activeChanged();

private slots:
    // Un bouton de la notification « terminé »
    void actionInvoked(uint id, const QString &key);

private:
    struct Message {
        QString title;
        QString body;
        QStringList actions;
        bool close = false;
    };
    struct Entry {
        QString path;
        uint notification = 0;
        // Une notification attend encore son identifiant : la suivante doit
        // la remplacer, pas s'y ajouter (petit fichier fini aussitôt)
        bool waiting = false;
        std::optional<Message> queued;
        bool finished = false;
    };

    void finish(int key, QQuickWebEngineDownloadRequest *download);
    void send(int key, const Message &message);
    void done(int key);

    QString m_directory;
    QHash<int, Entry> m_entries;
    int m_next = 1;
    // Notifications de fin encore cliquables : identifiant → fichier
    QHash<uint, QString> m_finished;
    int m_active = 0;
};
