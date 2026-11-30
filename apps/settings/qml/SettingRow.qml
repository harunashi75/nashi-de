import QtQuick
import QtQuick.Layouts

import NashiKit

// Ligne de réglage (maquette : .access-card) : titre et explication à
// gauche, contrôle à droite (interrupteur, bouton…).
//
//   SettingRow {
//       title: "Sourdine"
//       description: "Coupe le son."
//       NSwitch { … }
//   }
Rectangle {
    id: row

    property string title: ""
    property string description: ""
    property string iconName: ""

    // Contrôle placé à droite
    default property alias control: controlSlot.data

    Layout.fillWidth: true
    implicitHeight: Math.max(64, texts.implicitHeight + 26)

    radius: 18

    color: Theme.cardColor
    border.width: 1
    border.color: Theme.hairlineColor

    RowLayout {
        anchors {
            fill: parent
            leftMargin: 16
            rightMargin: 16
        }

        spacing: 14

        Rectangle {
            visible: row.iconName !== ""

            Layout.preferredWidth: 36
            Layout.preferredHeight: 36

            radius: 12
            color: Theme.accentSoftColor

            NIcon {
                anchors.centerIn: parent

                name: row.iconName
                tint: Theme.accentColor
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
                font.pixelSize: 13
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true

                visible: text !== ""
                text: row.description
                color: Theme.mutedTextColor
                font.pixelSize: 11
                wrapMode: Text.WordWrap
            }
        }

        Item {
            id: controlSlot

            Layout.preferredWidth: childrenRect.width
            Layout.preferredHeight: childrenRect.height
        }
    }
}
