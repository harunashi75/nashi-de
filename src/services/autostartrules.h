#pragma once

#include <QSet>
#include <QString>

class KDesktopFile;

// Règles communes au démarrage de la session (autostart.cpp) et à la page
// Démarrage de Réglages : les deux doivent voir les mêmes entrées.

// Entrées que Nashi démarre lui-même (shell, énergie, agent polkit…) :
// jamais lancées par l'autostart ni proposées dans Réglages
QSet<QString> nashiManagedAutostartIds();

// L'entrée est une application faite pour Nashi (OnlyShowIn, NotShowIn,
// TryExec). Hidden n'est pas regardé ici.
bool autostartTargetsNashi(const KDesktopFile &file);
