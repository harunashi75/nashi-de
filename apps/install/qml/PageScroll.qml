import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

// Une page plus haute que la fenêtre se fait défiler
Flickable {
    id: scroll

    default property alias content: column.data
    property alias spacing: column.spacing

    contentHeight: column.implicitHeight
    boundsBehavior: Flickable.StopAtBounds
    interactive: contentHeight > height
    clip: interactive
    // Toujours visible quand il y a une suite plus bas
    ScrollBar.vertical: NScrollBar {
        policy: scroll.interactive ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
        contentItem: Rectangle {
            radius: 2
            color: Theme.mutedTextColor
            opacity: 0.45
        }
    }

    ColumnLayout {
        id: column
        // De la place pour la barre, des deux côtés pour rester centré
        x: 14
        width: scroll.width - 28
        spacing: 0
    }
}
