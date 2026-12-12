pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

NWindow {
    id: window

    required property var client
    required property var session

    property string page: "write"
    // La scène Orbite, ou la vue d'origine
    property bool classic: false
    property string target: ""

    readonly property var targetInfo: client.drive(target)

    function duration(seconds) {
        if (seconds < 0)
            return ""
        if (seconds < 60)
            return seconds + " s"
        const minutes = Math.floor(seconds / 60)
        return minutes < 60 ? qsTr("%1 min %2 s").arg(minutes).arg(seconds % 60)
            : qsTr("%1 h %2 min").arg(Math.floor(minutes / 60)).arg(minutes % 60)
    }

    title: qsTr("Clé USB")
    iconSource: "qrc:/nashi/icons/org.nashi.Usb.svg"
    glyphSource: "qrc:/qt/qml/NashiKit/icons/app-usb.svg"
    width: 640
    height: 700
    minimumWidth: 480
    minimumHeight: 460
    visible: true

    NFileDialog {
        id: imageDialog

        title: qsTr("Choisir une image")
        width: Math.min(720, window.width - 40)
        height: Math.min(520, window.height - 40)
        patterns: ["*.iso", "*.img", "*.raw", "*.bin"]
        onChosen: paths => window.session.chooseImage(paths[0])
    }

    ConfirmDialog {
        id: confirm

        property var pending: null

        onConfirmed: {
            if (pending)
                pending()
            pending = null
        }
    }

    Shortcut {
        sequences: [StandardKey.Open]
        enabled: window.page === "write" && !window.session.running
        onActivated: imageDialog.openFor("open", "")
    }

    headerItems: [
        NViewButton {
            classic: window.classic
            onClicked: window.classic = !window.classic
        },
        NWindowButton {
            id: menuButton

            iconSource: "qrc:/qt/qml/NashiKit/icons/window-menu.svg"
            flat: true
            Accessible.name: qsTr("Menu de Clé USB")
            onClicked: appMenu.visible ? appMenu.close() : appMenu.popup(menuButton, width - appMenu.width, height + 8)
        }
    ]

    OrbitView {
        anchors.fill: parent
        visible: !window.classic
        client: window.client
        session: window.session
        onBrowse: imageDialog.openFor("open", "")
    }

    NMenu {
        id: appMenu

        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        NMenuItem {
            text: qsTr("Choisir une image…")
            enabled: !window.session.running
            onTriggered: { window.page = "write"; imageDialog.openFor("open", "") }
        }
        NMenuItem { text: qsTr("Actualiser"); onTriggered: window.client.refresh() }
    }

    Flickable {
        id: scroller

        visible: window.classic
        anchors.fill: parent
        anchors.margins: window.contentMargin
        anchors.topMargin: WindowMetrics.ContentTopMargin
        contentWidth: width
        contentHeight: column.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: NScrollBar {}

        ColumnLayout {
            id: column

            width: scroller.width - 10
            spacing: 12

            NSegmented {
                Layout.alignment: Qt.AlignHCenter
                implicitWidth: 320
                enabled: !window.session.running
                options: [
                    { value: "write", text: qsTr("Écrire une image") },
                    { value: "format", text: qsTr("Formater") }
                ]
                current: window.page
                onActivated: value => {
                    window.page = value
                    window.session.reset()
                }
            }

            // Avancement et résultat
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: status.implicitHeight + 28
                visible: window.session.state !== "idle"
                radius: Theme.radiusCard
                color: window.session.state === "failed" ? Theme.withAlpha(Theme.dangerColor, 0.16)
                    : window.session.state === "done" ? Theme.accentSoftColor : Theme.surfaceColor

                ColumnLayout {
                    id: status

                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 14
                    spacing: 8

                    Text {
                        Layout.fillWidth: true
                        textFormat: Text.PlainText
                        text: window.session.message
                        color: Theme.textColor
                        font.pixelSize: 13
                        font.weight: window.session.running ? Font.Normal : Font.DemiBold
                        wrapMode: Text.Wrap
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        visible: window.session.state === "writing" || window.session.state === "verifying"
                        height: 8
                        radius: 4
                        color: Theme.surfaceHoverColor

                        Rectangle {
                            width: parent.width * window.session.progress
                            height: parent.height
                            radius: 4
                            color: Theme.accentColor
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        visible: window.session.state === "writing" || window.session.state === "verifying"

                        Text {
                            Layout.fillWidth: true
                            text: qsTr("%1 %").arg(Math.round(window.session.progress * 100))
                                + (window.session.speed > 0 ? " · " + window.client.formatSize(window.session.speed) + "/s" : "")
                                + (window.session.remaining >= 0 ? " · " + qsTr("%1 restantes").arg(window.duration(window.session.remaining)) : "")
                            color: Theme.mutedTextColor
                            font.pixelSize: Theme.fontSmall
                        }
                        NButton {
                            text: qsTr("Annuler")
                            onClicked: window.session.cancel()
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        visible: !window.session.running

                        Item { Layout.fillWidth: true }
                        NButton {
                            visible: window.session.state === "done" && window.targetInfo.ejectable === true
                            text: qsTr("Éjecter la clé")
                            onClicked: window.session.eject()
                        }
                        NButton {
                            text: qsTr("OK")
                            onClicked: window.session.reset()
                        }
                    }
                }
            }

            WritePage {
                id: writePage

                Layout.fillWidth: true
                visible: window.page === "write"
                client: window.client
                session: window.session
                target: window.target
                onTargetPicked: path => window.target = path
                onChooseImage: imageDialog.openFor("open", "")
                onWriteRequested: {
                    const verify = writePage.verify
                    confirm.ask(qsTr("Écrire l'image sur la clé ?"),
                        qsTr("Toutes les données de « %1 » (%2, %3) seront effacées et remplacées par %4.")
                            .arg(window.targetInfo.name).arg(window.client.formatSize(window.targetInfo.size))
                            .arg(window.targetInfo.device).arg(window.session.image.name), [])
                    confirm.pending = () => window.session.write(window.target, verify)
                }
            }

            FormatPage {
                id: formatPage

                Layout.fillWidth: true
                visible: window.page === "format"
                client: window.client
                session: window.session
                target: window.target
                onTargetPicked: path => window.target = path
                onFormatRequested: {
                    confirm.ask(qsTr("Formater la clé ?"),
                        qsTr("Toutes les données de « %1 » (%2, %3) seront effacées.")
                            .arg(window.targetInfo.name).arg(window.client.formatSize(window.targetInfo.size))
                            .arg(window.targetInfo.device), [])
                    const fs = formatPage.filesystem
                    const table = formatPage.table
                    const label = formatPage.label
                    confirm.pending = () => window.session.format(window.target, table, fs, label)
                }
            }
        }
    }

    // Une image déposée sur la fenêtre
    DropArea {
        anchors.fill: parent
        keys: ["text/uri-list"]
        enabled: window.page === "write" && !window.session.running
        onDropped: drop => {
            if (drop.hasUrls)
                window.session.chooseImage(drop.urls[0].toString())
        }
    }
}
