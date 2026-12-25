import QtQuick
import NashiKit

// Le sujet de ce qui suit, dans la marge, ou au-dessus quand il n'y a pas
// de marge. Se pose dans une colonne, avant ce qu'il annonce
Item {
    id: spot

    property string text
    // L'espace au-dessus
    property real above: 34
    // À la hauteur de la première ligne d'à côté
    property real drop: 6

    width: parent?.width ?? 0
    height: above + note.room

    NMarginNote {
        id: note
        text: spot.text
        y: spot.above + (aside ? spot.drop : 0)
    }
}
