import QtQuick
import QtQuick.Effects

import NashiKit

// Photo de profil ronde ; à défaut, l'initiale, légère, sur un voile
Item {
    id: avatar

    property var user: ({})
    property int size: 36

    readonly property string label: (user.realName || user.userName || "?").trim()

    implicitWidth: size
    implicitHeight: size

    Rectangle {
        anchors.fill: parent

        visible: picture.status !== Image.Ready
        radius: width / 2
        color: Theme.veilColor
        border.width: 1
        border.color: Theme.lineColor

        Text {
            anchors.centerIn: parent

            text: avatar.label.charAt(0).toUpperCase()
            color: Theme.textColor
            font.pixelSize: Math.round(avatar.size * 0.42)
            font.weight: Font.Light
        }
    }

    Image {
        id: picture

        anchors.fill: parent

        source: avatar.user.iconFile ?? ""
        // Le service garde le même nom de fichier quand la photo change
        cache: false
        asynchronous: true
        fillMode: Image.PreserveAspectCrop
        sourceSize: Qt.size(avatar.size * 2, avatar.size * 2)
        visible: status === Image.Ready

        // Rendu logiciel : pas de masque, la photo reste carrée
        layer.enabled: GraphicsInfo.api !== GraphicsInfo.Software
        layer.effect: MultiEffect {
            maskEnabled: true
            maskSource: mask
            maskThresholdMin: 0.5
            maskSpreadAtMin: 1.0
        }
    }

    Rectangle {
        id: mask

        anchors.fill: parent

        radius: width / 2
        visible: false
        layer.enabled: true
        layer.smooth: true
    }
}
