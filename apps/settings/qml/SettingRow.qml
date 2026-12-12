import QtQuick
import QtQuick.Layouts

import NashiKit

// Ligne de réglage (maquette : .group .row) : titre et explication à
// gauche, contrôle à droite (interrupteur, bouton…).
//
//   SettingRow {
//       title: qsTr("Sourdine")
//       description: qsTr("Coupe le son.")
//       OrbitSwitch { … }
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
    implicitHeight: Math.max(57, texts.implicitHeight + 24, controlSlot.implicitHeight + 12)

    radius: 23

    color: "transparent"

    Rectangle {
        visible: row.divider
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.leftMargin: 15
        anchors.rightMargin: 15
        height: 1
        color: Theme.hairlineColor
    }

    RowLayout {
        anchors {
            fill: parent
            leftMargin: 16
            rightMargin: 16
        }

        spacing: 14

        Loader {
            active: row.leading !== null
            visible: active
            sourceComponent: row.leading
        }

        Rectangle {
            visible: row.iconName !== ""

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
                font.pixelSize: 14
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true

                visible: text !== ""
                text: row.description
                color: Theme.mutedTextColor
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
