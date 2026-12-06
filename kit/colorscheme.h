#pragma once

#include <QString>

class KConfig;

// Schéma de couleurs des applications KDE, appliqué sans
// plasma-apply-colorscheme (plasma-workspace) : mêmes groupes copiés dans
// kdeglobals, mêmes signaux pour que les applications ouvertes suivent.
namespace NashiColorScheme
{
// Copie le schéma (fichier .colors) dans globals. Renvoie faux si le
// fichier est illisible ; changed dit si quelque chose a été écrit.
bool apply(const QString &schemeFile, const QString &name, KConfig &globals, bool *changed = nullptr);

// Fondu de KWin, puis « palette changée » pour les applications KDE
void notifyApplications();
}
