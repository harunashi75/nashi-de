#pragma once

#include <QString>

// Firefox en Calme (data/themes/firefox) : la feuille de style Nashi dans les
// profils de Firefox. Un profil qui a sa propre feuille n'est pas touché.
namespace NashiFirefoxTheme
{
// Installe ou met à jour les feuilles de sourceDir dans les profils listés par
// firefoxDir/profiles.ini. Vrai si un fichier a changé.
bool apply(const QString &firefoxDir, const QString &sourceDir);
}
