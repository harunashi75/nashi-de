import QtQuick
import QtQuick.Layouts

// Un groupe, en Calme : pas de carte, à peine un voile et un trait fin.
// Les enfants s'empilent dans une colonne (ColumnLayout) avec une marge.
Rectangle {
    id: card

    default property alias content: column.data

    property alias spacing: column.spacing
    property int padding: 16

    implicitHeight: column.implicitHeight + 2 * padding

    radius: Theme.radiusCard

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
