import QtQuick
import QtQuick.Controls

// Icône symbolique du thème (Breeze), teintée aux couleurs Nashi.
// Décorative : à placer sous une MouseArea si elle doit être cliquable.
Button {
    id: root

    property string name: ""
    property url source: ""
    property color tint: "#888888"
    property int size: 18

    implicitWidth: size
    implicitHeight: size

    icon.name: root.name
    icon.source: root.source
    icon.width: root.size
    icon.height: root.size
    icon.color: root.tint

    display: AbstractButton.IconOnly
    flat: true
    padding: 0
    background: null
    focusPolicy: Qt.NoFocus
    hoverEnabled: false
    // Un Button actif avalerait les clics du bouton qui le porte
    enabled: false
}
