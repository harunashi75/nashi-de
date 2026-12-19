#pragma once

#include <QString>
#include <QStringList>

// Les autres noms d'une application, pour la retrouver quand on la nomme
// autrement que dans la langue du menu : son nom d'origine (« Calculator »,
// que les fichiers .desktop gardent à côté des traductions) et ses mots-clés.
// Rien de ça n'est écrit dans Nashi : tout vient des fichiers .desktop,
// traduits par leurs auteurs dans toutes les langues.
namespace AppNames
{
// Noms d'origine et mots-clés (toutes langues), sans accents ni majuscules
QStringList alternatives(const QString &desktopFilePath);

// `wanted` est ce nom, entier ou contenu dans l'un d'eux (3 lettres au moins)
bool matches(const QString &desktopFilePath, const QString &wanted);
}
