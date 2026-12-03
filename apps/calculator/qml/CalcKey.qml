import QtQuick
import QtQuick.Controls
import NashiKit

// Touche de la calculatrice (maquette : .calc-keys button)
Button {
    id: key

    // "digit", "utility", "op" ou "primary"
    property string kind: "digit"

    readonly property color base:
        kind === "primary" ? Theme.accentColor
        : kind === "op" ? Qt.tint(Theme.surfaceColor, Theme.withAlpha(Theme.accentColor, 0.18))
        : kind === "utility" ? Qt.tint(Theme.surfaceColor, Theme.withAlpha(Theme.mutedTextColor, 0.13))
        : Theme.surfaceColor

    // Un clic ne prend pas le focus : le clavier reste à la fenêtre
    focusPolicy: Qt.TabFocus
    hoverEnabled: true
    padding: 0

    contentItem: Text {
        text: key.text
        color: key.kind === "primary" ? Theme.inkColor : Theme.textColor
        font.pixelSize: key.kind === "primary" ? 25 : key.kind === "utility" ? 17 : 21
        font.features: ({ tnum: 1 })
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        radius: 19
        color: key.down ? Qt.darker(key.base, 1.12)
            : key.hovered ? (Theme.darkMode ? Qt.lighter(key.base, 1.18) : Qt.darker(key.base, 1.04))
            : key.base
        border.width: key.visualFocus ? 2 : 0
        border.color: key.kind === "primary" ? Theme.textColor : Theme.accentTextColor
    }
}
