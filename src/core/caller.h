#pragma once

#include <QString>
#include <QStringList>

class QDBusConnection;

namespace Core {

// Le programme qui envoie un message D-Bus, pour Nashi Core et Airi
struct Caller {
    // Ce qui l'identifie dans les permissions : le chemin de l'exécutable, ou
    // celui du script pour un interpréteur (python3, bash, node…), sinon
    // « toujours autoriser python » vaudrait pour tous les scripts Python
    QString program;
    // Ce qu'on montre : le nom du programme ou du script
    QString name;
    // Faux pour du code sans fichier à lui (bash -c, python -c, python -m, un
    // interpréteur seul) : « toujours » vaudrait pour n'importe quel code
    bool lasting = true;
    // Un composant de Nashi : il pose lui-même ses questions
    bool trusted = false;

    bool known() const { return !program.isEmpty(); }

    // Le programme d'un processus, depuis /proc ; « root » remplace /proc
    // dans les tests
    static Caller fromProcess(qint64 pid, const QString &root = QStringLiteral("/proc"));
    // Le programme derrière un nom du bus (« :1.42 »)
    static Caller fromBus(const QDBusConnection &bus, const QString &service);

    // Vrai si « program » est l'un des exécutables donnés (chemins réels)
    bool isOneOf(const QStringList &executables) const;
};

}
