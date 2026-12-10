#pragma once

#include <QObject>
#include <QStringList>

// Un second lancement confie ses liens et fichiers à la fenêtre ouverte
class TorrentRemote : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.nashi.Torrent")

public:
    using QObject::QObject;

public slots:
    Q_SCRIPTABLE void Open(const QStringList &sources) { emit opened(sources); }

signals:
    void opened(const QStringList &sources);
};
