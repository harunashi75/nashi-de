#pragma once

#include <QString>

// Les fichiers neufs que la ligne ouvre dans LibreOffice : « nouvelle page
// lettre à Paul », « nouveau tableau budget ».
namespace OfficeFile
{

// LibreOffice, celui d'Arch ou celui de Flathub ; vide s'il n'est pas là
QString program();

// Un nom qui peut servir de nom de fichier
QString cleanName(const QString &name);

// Crée « folder/name.suffix » vide, sans rien écraser (« name 2 » si le nom est
// pris), et rend son chemin ; vide en cas d'échec. LibreOffice ouvre un fichier
// vide comme un document neuf, et l'enregistre à cette place.
QString create(const QString &folder, const QString &name, const QString &suffix);

}
