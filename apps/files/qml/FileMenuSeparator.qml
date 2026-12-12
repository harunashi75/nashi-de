pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NashiKit

// Séparateur des menus de Nashi Files
MenuSeparator {
    topPadding: 4
    bottomPadding: 4
    leftPadding: 10
    rightPadding: 10
    contentItem: Rectangle {
        implicitHeight: 1
        color: Theme.borderColor
    }
}
