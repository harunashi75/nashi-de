import QtQuick
import QtQuick.Layouts

// Carte Nashi (maquette Nashi DE 1.1 : .group) : surface unie, grands
// coins. Les enfants s'empilent dans une colonne (ColumnLayout) avec
// une marge intérieure.
Rectangle {
    id: card

    default property alias content: column.data

    property alias spacing: column.spacing
    property int padding: 15

    implicitHeight: column.implicitHeight + 2 * padding

    radius: Theme.radiusMedium

    color: Theme.veilColor
    border.width: 1
    border.color: Theme.lineColor

    ColumnLayout {
        id: column

        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            margins: card.padding
        }

        spacing: 10
    }
}
