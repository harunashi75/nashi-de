#pragma once

#include <QObject>
#include <QStringList>

#include <functional>

// Un second lancement confie ses liens et fichiers à la fenêtre ouverte ; le
// bureau y lit les transferts et les met en pause
class TorrentRemote : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.nashi.Torrent")

public:
    using QObject::QObject;

    // Fourni par main : la liste des transferts en JSON
    std::function<QString()> summary;

public slots:
    Q_SCRIPTABLE void Open(const QStringList &sources) { emit opened(sources); }
    Q_SCRIPTABLE QString Transfers() { return summary ? summary() : QString(); }
    Q_SCRIPTABLE void PauseAll() { emit pauseRequested(true); }
    Q_SCRIPTABLE void ResumeAll() { emit pauseRequested(false); }

signals:
    // La liste des transferts a changé : le bureau la relit
    Q_SCRIPTABLE void Changed();
    void opened(const QStringList &sources);
    void pauseRequested(bool paused);
};
