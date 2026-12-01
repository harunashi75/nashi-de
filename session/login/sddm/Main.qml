import QtQuick
import QtQuick.Controls.Basic as Controls
import QtQuick.Layouts

Item {
    id: greeter

    width: 1024
    height: 768

    readonly property bool wide: width >= 820
    readonly property bool shortScreen: height < 600
    readonly property int outerMargin: shortScreen ? 12 : 20
    property date now: new Date()
    property bool signingIn: false
    property string failure: ""
    readonly property color foreground: "#f4efff"
    readonly property color muted: "#ccc3dc"
    readonly property color accent: "#c5b5ff"

    function signIn() {
        if (signingIn || username.text.length === 0 || session.currentIndex < 0)
            return

        failure = ""
        signingIn = true
        sddm.login(username.text, password.text, session.currentIndex)
        password.clear()
    }

    Timer {
        interval: 1000
        running: true
        repeat: true
        onTriggered: greeter.now = new Date()
    }

    Connections {
        target: sddm

        function onLoginFailed() {
            greeter.signingIn = false
            greeter.failure = qsTr("Connexion refusée. Vérifiez votre identifiant et votre mot de passe.")
            password.forceActiveFocus()
        }
    }

    NWallpaper {
        anchors.fill: parent
    }

    Rectangle {
        anchors.fill: parent
        color: "#52101423"
    }

    Controls.ScrollView {
        id: scroll

        anchors.fill: parent
        contentWidth: availableWidth
        contentHeight: Math.max(availableHeight, layout.implicitHeight + 2 * greeter.outerMargin)
        Controls.ScrollBar.horizontal.policy: Controls.ScrollBar.AlwaysOff

        Item {
            width: parent.width
            height: scroll.contentHeight

            RowLayout {
                id: layout

                anchors.centerIn: parent
                width: Math.min(parent.width - 2 * greeter.outerMargin, greeter.wide ? 820 : 424)
                spacing: 44

                ColumnLayout {
                    visible: greeter.wide
                    Layout.fillWidth: true
                    Layout.preferredWidth: 352
                    Layout.maximumWidth: 352
                    spacing: 2

                    Controls.Label {
                        Layout.fillWidth: true
                        text: greeter.now.toLocaleTimeString(Qt.locale(), Locale.ShortFormat)
                        color: greeter.foreground
                        font.pixelSize: 76
                        font.weight: Font.Medium
                        fontSizeMode: Text.HorizontalFit
                        minimumPixelSize: 52
                    }

                    Controls.Label {
                        Layout.fillWidth: true
                        text: greeter.now.toLocaleDateString(Qt.locale(), Locale.LongFormat)
                        color: greeter.muted
                        font.pixelSize: 19
                        wrapMode: Text.WordWrap
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 408
                    Layout.maximumWidth: 424
                    implicitHeight: form.implicitHeight + 2 * form.anchors.margins
                    radius: 28
                    color: "#f0212031"
                    border.color: "#50c5b5ff"

                    ColumnLayout {
                        id: form

                        anchors.fill: parent
                        anchors.margins: greeter.shortScreen ? 18 : 28
                        spacing: greeter.shortScreen ? 5 : 9

                        Controls.Label {
                            text: "Nashi DE"
                            color: greeter.foreground
                            font.pixelSize: 28
                            font.weight: Font.DemiBold
                            Layout.bottomMargin: greeter.shortScreen ? 6 : 13
                        }

                        Controls.Label {
                            text: qsTr("Identifiant")
                            color: greeter.muted
                        }

                        LoginField {
                            id: username
                            text: userModel.lastUser
                            Accessible.name: qsTr("Identifiant")
                            KeyNavigation.tab: password
                            onAccepted: password.forceActiveFocus()
                        }

                        Controls.Label {
                            text: qsTr("Mot de passe")
                            color: greeter.muted
                            Layout.topMargin: 4
                        }

                        LoginField {
                            id: password
                            echoMode: TextInput.Password
                            inputMethodHints: Qt.ImhHiddenText | Qt.ImhSensitiveData | Qt.ImhNoPredictiveText
                            Accessible.name: qsTr("Mot de passe")
                            KeyNavigation.tab: session
                            onAccepted: greeter.signIn()
                        }

                        Controls.Label {
                            text: qsTr("Session")
                            color: greeter.muted
                            Layout.topMargin: 4
                        }

                        LoginCombo {
                            id: session
                            model: sessionModel
                            textRole: "name"
                            currentIndex: count > 0 ? Math.max(0, sessionModel.lastIndex) : -1
                            Accessible.name: qsTr("Session")
                        }

                        Controls.Label {
                            visible: keyboardLayout.visible
                            text: qsTr("Disposition du clavier")
                            color: greeter.muted
                            Layout.topMargin: 4
                        }

                        LoginCombo {
                            id: keyboardLayout
                            visible: count > 1
                            model: keyboard.layouts
                            textRole: "longName"
                            currentIndex: keyboard.currentLayout
                            Accessible.name: qsTr("Disposition du clavier")
                            onActivated: index => keyboard.currentLayout = index
                        }

                        Controls.Label {
                            Layout.fillWidth: true
                            visible: text.length > 0
                            text: greeter.failure
                            color: "#ffadbc"
                            wrapMode: Text.WordWrap
                        }

                        Controls.Button {
                            id: submit
                            Layout.fillWidth: true
                            Layout.topMargin: 9
                            implicitHeight: greeter.shortScreen ? 38 : 44
                            text: greeter.signingIn ? qsTr("Connexion…") : qsTr("Se connecter")
                            enabled: !greeter.signingIn && username.text.length > 0 && session.currentIndex >= 0
                            onClicked: greeter.signIn()

                            contentItem: Controls.Label {
                                text: submit.text
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                font.weight: Font.DemiBold
                                color: "#21183d"
                                opacity: submit.enabled ? 1 : 0.6
                            }

                            background: Rectangle {
                                radius: 13
                                color: submit.down ? "#ac98f4" : greeter.accent
                                opacity: submit.enabled ? 1 : 0.58
                                border.width: submit.activeFocus ? 2 : 0
                                border.color: "#ffffff"
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.topMargin: 3
                            spacing: 8

                            Controls.Button {
                                Layout.fillWidth: true
                                Layout.preferredHeight: greeter.shortScreen ? 30 : implicitHeight
                                visible: sddm.canReboot
                                text: qsTr("Redémarrer")
                                flat: true
                                palette.buttonText: greeter.foreground
                                onClicked: sddm.reboot()
                            }

                            Controls.Button {
                                Layout.fillWidth: true
                                Layout.preferredHeight: greeter.shortScreen ? 30 : implicitHeight
                                visible: sddm.canPowerOff
                                text: qsTr("Éteindre")
                                flat: true
                                palette.buttonText: greeter.foreground
                                onClicked: sddm.powerOff()
                            }
                        }
                    }
                }
            }
        }
    }

    component LoginField: Controls.TextField {
        id: field
        Layout.fillWidth: true
        implicitHeight: greeter.shortScreen ? 35 : 43
        leftPadding: 12
        rightPadding: 12
        readOnly: greeter.signingIn
        color: greeter.foreground
        selectionColor: greeter.accent
        selectedTextColor: "#21183d"
        background: Rectangle {
            radius: 11
            color: "#171625"
            border.color: field.activeFocus ? greeter.accent : "#5a526d"
        }
    }

    component LoginCombo: Controls.ComboBox {
        id: combo

        Layout.fillWidth: true
        enabled: !greeter.signingIn
        leftPadding: 12
        palette.button: "#302d43"
        palette.buttonText: greeter.foreground
        palette.window: "#302d43"
        palette.text: greeter.foreground
        palette.highlight: greeter.accent
        palette.highlightedText: "#21183d"

        indicator: Text {
            x: combo.mirrored ? 12 : combo.width - width - 12
            y: (combo.height - height) / 2
            text: "▾"
            color: greeter.accent
            font.pixelSize: 18
        }

        background: Rectangle {
            implicitHeight: greeter.shortScreen ? 35 : 40
            radius: 11
            color: combo.palette.button
            border.color: combo.activeFocus ? greeter.accent : "#5a526d"
        }
    }

    Component.onCompleted: {
        if (username.text.length > 0)
            password.forceActiveFocus()
        else
            username.forceActiveFocus()
    }
}
