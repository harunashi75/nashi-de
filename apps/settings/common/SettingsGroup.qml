import QtQuick
import QtQuick.Layouts

// Un groupe de réglages, en Calme : ni carte ni voile, des rangées posées
// sur le papier, séparées d'un trait fin.
Item {
    id: group

    default property alias content: column.data

    property alias spacing: column.spacing
    property int padding: 0

    Layout.fillWidth: true
    implicitHeight: column.implicitHeight + 2 * padding

    ColumnLayout {
        id: column

        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            margins: group.padding
        }

        spacing: 0
    }
}
