import QtQuick
import QtQuick.Layouts

// Carte Nashi (maquette : .access-card, .theme-card) : fond de carte
// légèrement teinté d'accent, grands coins. Les enfants s'empilent
// dans une colonne (ColumnLayout) avec une marge intérieure.
Rectangle {
    id: card

    default property alias content: column.data

    property alias spacing: column.spacing
    property int padding: 16

    implicitHeight: column.implicitHeight + 2 * padding

    radius: 18

    color: Theme.cardColor

    border.width: 1
    border.color: Theme.hairlineColor

    // Teinte d'accent (accent-softer -> card-bg)
    Rectangle {
        anchors.fill: parent
        radius: parent.radius

        gradient: Gradient {
            orientation: Gradient.Horizontal

            GradientStop { position: 0.0; color: Theme.accentSofterColor }
            GradientStop { position: 1.0; color: "transparent" }
        }
    }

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
