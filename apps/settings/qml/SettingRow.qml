import QtQuick
import QtQuick.Layouts

import NashiKit

// Ligne de réglage, en Calme : le nom à l'encre et son explication en pâle à
// gauche, le contrôle à droite (interrupteur, mot…). Ni pastille ni icône.
//
//   SettingRow {
//       title: qsTr("Sourdine")
//       description: qsTr("Coupe le son.")
//       NSwitch { … }
//   }
Rectangle {
    id: row

    property string title: ""
    property string description: ""
    property string iconName: ""
    property bool divider: false
    // Élément à gauche à la place de l'icône (photo de profil…)
    property Component leading: null

    // Contrôle placé à droite
    default property alias control: controlSlot.data

    Layout.fillWidth: true
    implicitHeight: Math.max(54, texts.implicitHeight + 24, controlSlot.implicitHeight + 12)

    color: "transparent"

    Rectangle {
        visible: row.divider
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 1
        color: Theme.lineColor
    }

    RowLayout {
        anchors {
            fill: parent
            leftMargin: 0
            rightMargin: 0
        }

        spacing: 14

        Loader {
            active: row.leading !== null
            visible: active
            sourceComponent: row.leading
        }

        // Calme : plus de pastille d'icône ; iconName reste accepté
        Rectangle {
            visible: false

            Layout.preferredWidth: 36
            Layout.preferredHeight: 36

            radius: 12
            color: Theme.accentSoftColor

            NIcon {
                anchors.centerIn: parent

                name: row.iconName
                tint: Theme.accentTextColor
                size: 18
            }
        }

        ColumnLayout {
            id: texts

            Layout.fillWidth: true

            spacing: 2

            Text {
                Layout.fillWidth: true

                text: row.title
                color: Theme.textColor
                font.pixelSize: 15
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true

                visible: text !== ""
                text: row.description
                color: Theme.subtleTextColor
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
        }

        Item {
            id: controlSlot

            Layout.preferredWidth: childrenRect.width
            implicitHeight: childrenRect.height
        }
    }
}
