import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

// Cadre d'une page de ressource : titre, modèle, puis le contenu
Flickable {
    id: frame

    property string title
    property string subtitle
    default property alias content: column.data

    contentHeight: column.implicitHeight + 8
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: NScrollBar {}

    ColumnLayout {
        id: column

        width: frame.width - 14
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Text {
                text: frame.title
                color: Theme.textColor
                font.pixelSize: 22
                font.weight: Font.DemiBold
            }

            Text {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                text: frame.subtitle
                color: Theme.mutedTextColor
                font.pixelSize: Theme.fontBody
                horizontalAlignment: Text.AlignRight
                elide: Text.ElideRight
            }
        }
    }
}
