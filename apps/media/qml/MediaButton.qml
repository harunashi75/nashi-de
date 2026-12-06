import QtQuick
import QtQuick.Controls
import NashiKit

// Bouton rond des commandes de lecture, toujours clair sur fond sombre
AbstractButton {
    id: button

    property string glyph: ""
    property string label: ""
    property bool highlighted: false
    // Fonction active (sous-titres affichés, boucle…) : pictogramme à l'accent
    property bool active: false
    property int glyphSize: 20

    implicitWidth: highlighted ? 42 : 36
    implicitHeight: 36
    hoverEnabled: true
    // Le clavier reste aux raccourcis après un clic
    focusPolicy: Qt.TabFocus
    opacity: enabled ? 1 : 0.4
    scale: pressed ? 0.92 : 1
    Accessible.name: label
    ToolTip.text: label
    ToolTip.visible: hovered
    ToolTip.delay: 600

    contentItem: Item {
        NIcon {
            visible: button.glyph !== ""
            anchors.centerIn: parent
            source: button.glyph !== "" ? "qrc:/nashi/media/" + button.glyph + ".svg" : ""
            tint: button.active ? Theme.accentColor : "#ffffff"
            size: button.glyphSize
        }
    }

    background: Rectangle {
        radius: height / 2
        color: button.hovered ? "#35ffffff" : button.highlighted ? "#20ffffff" : "transparent"
        border.width: button.visualFocus ? 2 : 0
        border.color: Theme.accentColor
    }
}
