import QtQuick
import NashiKit

// Un intertitre, petit, en capitales espacées
Text {
    width: parent ? parent.width : 0
    topPadding: 30
    bottomPadding: 6
    font.pixelSize: Theme.scaled(12)
    font.letterSpacing: 2.4
    font.capitalization: Font.AllUppercase
    color: Theme.subtleTextColor
}
