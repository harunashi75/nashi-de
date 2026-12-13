pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiKit

// Écrire une image sur la clé
ColumnLayout {
    id: page

    required property var client
    required property var session
    property string target: ""
    property bool verify: true

    signal targetPicked(string path)
    signal chooseImage()
    signal writeRequested()

    readonly property var image: session.image
    readonly property bool fits: target !== "" && session.fits(target)
    readonly property bool ready: session.hasImage && target !== "" && fits && !session.running

    spacing: 12

    NCard {
        Layout.fillWidth: true

        Text {
            text: qsTr("1. Image")
            color: Theme.mutedTextColor
            font.pixelSize: 13
            font.weight: Font.DemiBold
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Rectangle {
                Layout.preferredWidth: 44
                Layout.preferredHeight: 44
                radius: 16
                color: Theme.accentSofterColor

                NIcon {
                    anchors.centerIn: parent
                    source: "qrc:/qt/qml/NashiKit/icons/place-drive.svg"
                    tint: Theme.accentColor
                    size: 22
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text {
                    Layout.fillWidth: true
                    textFormat: Text.PlainText
                    text: page.session.hasImage ? page.image.name : qsTr("Aucune image choisie")
                    color: Theme.textColor
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    elide: Text.ElideMiddle
                }
                Text {
                    Layout.fillWidth: true
                    textFormat: Text.PlainText
                    text: page.session.hasImage
                        ? [page.image.kind === "iso" ? "ISO" : qsTr("Image disque"), page.image.label,
                           page.client.formatSize(page.image.size)].filter(x => x).join(" · ")
                        : qsTr("Une ISO de distribution Linux, ou une image disque (.img).")
                    color: Theme.mutedTextColor
                    font.pixelSize: Theme.fontSmall
                    elide: Text.ElideRight
                }
            }
            NButton {
                text: page.session.hasImage ? qsTr("Changer…") : qsTr("Choisir une image…")
                primary: !page.session.hasImage
                enabled: !page.session.running
                onClicked: page.chooseImage()
            }
        }

        Text {
            Layout.fillWidth: true
            visible: page.image.warning !== undefined && page.image.warning !== ""
            textFormat: Text.PlainText
            text: page.image.warning ?? ""
            color: page.session.hasImage ? Theme.mutedTextColor : Theme.dangerColor
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.Wrap
        }
    }

    NCard {
        Layout.fillWidth: true

        Text {
            text: qsTr("2. Clé USB")
            color: Theme.mutedTextColor
            font.pixelSize: 13
            font.weight: Font.DemiBold
        }
        TargetPicker {
            Layout.fillWidth: true
            client: page.client
            session: page.session
            chosen: page.target
            locked: page.session.running
            onPicked: path => page.targetPicked(path)
        }
        Text {
            Layout.fillWidth: true
            visible: page.session.hasImage && page.target !== "" && !page.fits
            text: qsTr("Cette clé est plus petite que l'image.")
            color: Theme.dangerColor
            font.pixelSize: Theme.fontSmall
        }
    }

    NCard {
        Layout.fillWidth: true

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text { text: qsTr("Vérifier après l'écriture"); color: Theme.textColor; font.pixelSize: 13 }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Relit la clé et la compare à l'image : plus long, mais une clé défectueuse est repérée.")
                    color: Theme.mutedTextColor
                    font.pixelSize: Theme.fontCaption
                    wrapMode: Text.Wrap
                }
            }
            NSwitch {
                checked: page.verify
                enabled: !page.session.running
                Accessible.name: qsTr("Vérifier après l'écriture")
                onToggled: value => page.verify = value
            }
        }
    }

    NButton {
        Layout.alignment: Qt.AlignRight
        primary: true
        enabled: page.ready
        text: qsTr("Écrire sur la clé…")
        onClicked: page.writeRequested()
    }
}
