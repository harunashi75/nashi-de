#pragma once

#include <QString>

// Retrouve un dossier ou un fichier à partir de ce qu'on tape dans la ligne :
// « /home/haru/Downloads/archnashi », « ~/Downloads », « downloads/archnashi »,
// « /home/downloads/archnashi » (un chemin approximatif).
//
// Dans l'ordre : le chemin tel quel ; relatif au dossier personnel ; son
// premier nom comme un dossier connu (« downloads », « téléchargements »…) ;
// puis, pour un chemin absolu qui n'existe pas, en retirant ses premiers
// éléments un à un (« /home/downloads/archnashi » → « downloads/archnashi »).
// Les majuscules et les accents ne comptent pas. Chaîne vide si rien n'existe.
namespace PathResolve {

// Le dossier que tout le monde nomme (« downloads », « bureau »…) ; vide sinon
QString standardFolder(const QString &folded);

QString resolve(const QString &text, const QString &home);

}
