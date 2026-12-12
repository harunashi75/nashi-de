pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import NashiKit
import NashiSettings

// Démarrage : applications ouvertes à la connexion, écran de connexion
ColumnLayout {
    id: page

    readonly property var login: LoginSettings.settings
    readonly property var users: AccountSettings.users.map(user => ({
        id: user.userName, label: user.realName && user.realName !== user.userName
            ? user.realName + " (" + user.userName + ")" : user.userName
    }))
    readonly property var sessions: LoginSettings.sessions.map(session => ({ id: session.id, label: session.name }))
    // Session Nashi par défaut pour la connexion automatique
    readonly property string defaultSession: LoginSettings.sessions.some(session => session.id === "nashi")
        ? "nashi" : (LoginSettings.sessions[0]?.id ?? "")
    // Fond du bureau Nashi, s'il s'agit d'une image
    readonly property string desktopWallpaper: /\.(png|jpe?g|webp)$/i.test(ThemeManager.wallpaper)
        ? ThemeManager.wallpaper : ""

    spacing: 10

    PageHeader {
        title: qsTr("Démarrage")
        subtitle: qsTr("Applications ouvertes à la connexion et écran de connexion")
    }

    ErrorBanner {
        id: errorBanner
    }

    Connections {
        target: AutostartSettings
        function onFailed(message) { errorBanner.show(message) }
    }

    SectionLabel { text: qsTr("Applications au démarrage") }

    SettingsGroup {
        Repeater {
            model: AutostartSettings.entries

            delegate: SettingRow {
                id: entryRow

                required property var modelData
                required property int index

                divider: index > 0
                title: modelData.name
                // Une description qui répète le nom n'apprend rien : la commande
                description: modelData.comment !== "" && modelData.comment !== modelData.name
                    ? modelData.comment : modelData.command
                leading: Component {
                    Rectangle {
                        implicitWidth: 36
                        implicitHeight: 36
                        radius: 12
                        color: Theme.accentSoftColor

                        NIcon {
                            anchors.centerIn: parent
                            name: entryRow.modelData.icon !== "" ? entryRow.modelData.icon
                                : "application-x-executable-symbolic"
                            // Icône d'application en couleurs ; glyphe Nashi sinon
                            tint: entryRow.modelData.icon !== "" ? "transparent" : Theme.accentTextColor
                            size: 22
                        }
                    }
                }

                Row {
                    spacing: 10

                    NWindowButton {
                        anchors.verticalCenter: parent.verticalCenter
                        visible: entryRow.modelData.removable
                        iconSource: "qrc:/qt/qml/NashiKit/icons/window-close.svg"
                        Accessible.name: qsTr("Retirer %1").arg(entryRow.modelData.name)
                        onClicked: AutostartSettings.remove(entryRow.modelData.id)
                    }
                    OrbitSwitch {
                        anchors.verticalCenter: parent.verticalCenter
                        Accessible.name: qsTr("Ouvrir %1 à la connexion").arg(entryRow.modelData.name)
                        checked: entryRow.modelData.enabled
                        onToggled: value => AutostartSettings.setEnabled(entryRow.modelData.id, value)
                    }
                }
            }
        }

        SettingRow {
            divider: AutostartSettings.entries.length > 0
            title: AutostartSettings.entries.length > 0 ? qsTr("Ajouter") : qsTr("Aucune application au démarrage")
            description: qsTr("Une application installée, ou un script exécutable.")
            iconName: "system-run-symbolic"

            Row {
                spacing: 8

                NButton {
                    text: qsTr("Application…")
                    onClicked: appDialog.start()
                }
                NButton {
                    text: qsTr("Script…")
                    onClicked: scriptDialog.openFor("open", "")
                }
            }
        }
    }

    Text {
        Layout.fillWidth: true

        text: qsTr("Les services du système (portefeuille, méthode de saisie…) démarrent toujours et ne sont pas listés.")
        color: Theme.mutedTextColor
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    SectionLabel { text: qsTr("Écran de connexion") }

    Text {
        Layout.fillWidth: true

        visible: !LoginSettings.available
        text: qsTr("L’écran de connexion Nashi n’est pas installé (paquet nashi-greeter-git).")
        color: Theme.mutedTextColor
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    SettingsGroup {
        visible: LoginSettings.available
        enabled: !LoginSettings.busy

        SettingRow {
            title: qsTr("Écran de chargement")
            description: qsTr("Airi et son souffle, le temps que le bureau se charge.")

            OrbitSwitch {
                Accessible.name: qsTr("Écran de chargement")
                checked: ThemeManager.sessionSplash
                onToggled: value => ThemeManager.sessionSplash = value
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Connexion automatique")
            description: qsTr("Ouvrir une session sans mot de passe au démarrage de l’ordinateur.")
            iconName: "preferences-system-login-symbolic"

            OrbitSwitch {
                Accessible.name: qsTr("Connexion automatique")
                checked: page.login.autologinUser !== ""
                onToggled: value => {
                    if (!value) {
                        LoginSettings.set("autologinUser", "")
                        return
                    }
                    LoginSettings.set("autologinUser", AccountSettings.currentUser.userName ?? "")
                    if (page.login.autologinSession === "")
                        LoginSettings.set("autologinSession", page.defaultSession)
                }
            }
        }

        SettingRow {
            visible: page.login.autologinUser !== ""
            divider: true
            title: qsTr("Compte")

            SettingCombo {
                Accessible.name: qsTr("Compte ouvert automatiquement")
                model: page.users
                selectedId: page.login.autologinUser
                placeholder: page.login.autologinUser
                onChosen: id => LoginSettings.set("autologinUser", id)
            }
        }

        SettingRow {
            visible: page.login.autologinUser !== ""
            divider: true
            title: qsTr("Session")

            SettingCombo {
                Accessible.name: qsTr("Session ouverte automatiquement")
                model: page.sessions
                selectedId: page.login.autologinSession
                placeholder: page.login.autologinSession
                onChosen: id => LoginSettings.set("autologinSession", id)
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Compte proposé")

            SettingCombo {
                Accessible.name: qsTr("Compte proposé")
                model: [{ id: "", label: qsTr("Le dernier utilisé") }].concat(page.users)
                selectedId: page.login.preselectedUser
                placeholder: page.login.preselectedUser
                onChosen: id => LoginSettings.set("preselectedUser", id)
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Session proposée")

            SettingCombo {
                Accessible.name: qsTr("Session proposée")
                model: [{ id: "", label: qsTr("La dernière utilisée") }].concat(page.sessions)
                selectedId: page.login.preselectedSession
                placeholder: page.login.preselectedSession
                onChosen: id => LoginSettings.set("preselectedSession", id)
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Afficher l’horloge")

            OrbitSwitch {
                Accessible.name: qsTr("Afficher l’horloge")
                checked: page.login.showClock === true
                onToggled: value => LoginSettings.set("showClock", value)
            }
        }

        SettingRow {
            divider: true
            title: qsTr("Fond d’écran")
            description: page.login.wallpaperName !== "" ? page.login.wallpaperName : qsTr("Fond Nashi.")

            Row {
                spacing: 8

                NButton {
                    visible: page.desktopWallpaper !== "" && page.desktopWallpaper !== page.login.wallpaper
                    text: qsTr("Fond du bureau")
                    onClicked: LoginSettings.set("wallpaper", page.desktopWallpaper)
                }
                NButton {
                    text: qsTr("Image…")
                    onClicked: loginWallpaperDialog.openFor("open", "")
                }
                NButton {
                    visible: page.login.wallpaper !== ""
                    text: qsTr("Par défaut")
                    onClicked: LoginSettings.set("wallpaper", "")
                }
            }
        }
    }

    // Un seul mot de passe pour tous les changements
    RowLayout {
        Layout.fillWidth: true

        visible: LoginSettings.available && (LoginSettings.dirty || LoginSettings.busy)
        spacing: 8

        Text {
            Layout.fillWidth: true
            text: LoginSettings.busy ? qsTr("Enregistrement…")
                : qsTr("Le mot de passe d’un administrateur sera demandé pour enregistrer.")
            color: Theme.mutedTextColor
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
        NButton {
            text: qsTr("Annuler")
            enabled: !LoginSettings.busy
            onClicked: LoginSettings.revert()
        }
        NButton {
            primary: true
            text: qsTr("Appliquer")
            enabled: !LoginSettings.busy
            onClicked: LoginSettings.apply()
        }
    }

    Connections {
        target: LoginSettings
        function onFailed(message) { errorBanner.show(message) }
    }

    NFileDialog {
        id: loginWallpaperDialog

        title: qsTr("Fond de l’écran de connexion")
        patterns: ["*.png", "*.jpg", "*.jpeg", "*.webp"]
        onChosenUrls: urls => LoginSettings.set("wallpaper", urls[0])
    }

    AutostartAppDialog { id: appDialog }

    NFileDialog {
        id: scriptDialog

        title: qsTr("Choisir un script")
        onChosenUrls: urls => AutostartSettings.addScript(urls[0])
    }
}
