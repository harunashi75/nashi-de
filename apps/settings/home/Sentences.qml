pragma ComponentBehavior: Bound

import QtQuick

import NashiKit
import NashiSettings

// L'accueil de Réglages : ce qu'on change le plus, dit en phrases. Sous
// chaque sujet, les pages qui savent tout le reste.
Column {
    id: page

    // Toutes les pages (Main.qml, « groups ») et ce qu'on a tapé
    required property var entries
    property string filter: ""
    // Des phrases répondent à la recherche
    readonly property bool found: bands.some(band => shownIn(band).length > 0)

    signal asked(string id)
    signal failed(string message)

    spacing: 0

    function choices(labels) {
        return Object.keys(labels).map(id => ({ id: id, label: labels[id] }))
    }

    function minutes(seconds) {
        return seconds < 60 ? qsTr("%1 secondes").arg(seconds)
            : seconds === 3600 ? qsTr("1 heure")
            : seconds > 3600 && seconds % 3600 === 0 ? qsTr("%1 heures").arg(seconds / 3600)
            : seconds === 60 ? qsTr("1 minute") : qsTr("%1 minutes").arg(Math.round(seconds / 60))
    }

    // ------------------------------------------------------------
    // Apparence
    // ------------------------------------------------------------

    readonly property var look: ({
        text: qsTr("Le thème est {theme}, avec la couleur {accent}."),
        words: {
            theme: {
                label: ThemeManager.mode === "auto" ? qsTr("clair le jour, sombre le soir")
                    : ThemeManager.mode === "light" ? qsTr("clair") : qsTr("sombre"),
                selected: ThemeManager.mode,
                choices: choices({ light: qsTr("clair"), dark: qsTr("sombre"), auto: qsTr("selon l’heure") }),
                choose: id => ThemeManager.mode = id,
            },
            accent: {
                label: (Theme.accentNames[Theme.nashiPalette] ?? Theme.accentNames.pear).toLowerCase(),
                selected: Theme.nashiPalette,
                choices: Object.keys(Theme.accentNames).map(id => ({ id: id, label: Theme.accentNames[id].toLowerCase() })),
                choose: id => ThemeManager.palette = id,
            },
        },
    })
    readonly property var size: {
        const sizes = { 100: qsTr("normale"), 115: qsTr("grande"), 130: qsTr("très grande") }
        return {
            text: qsTr("Le texte est de taille {size}."),
            words: { size: {
                label: sizes[ThemeManager.textSize] ?? ThemeManager.textSize + " %",
                selected: ThemeManager.textSize, choices: choices(sizes),
                choose: id => ThemeManager.textSize = Number(id),
            } },
        }
    }

    // ------------------------------------------------------------
    // Écran et énergie : le profil en cours (secteur, batterie)
    // ------------------------------------------------------------

    readonly property var policy: PowerSettings.policy
    readonly property bool powerReady: PowerSettings.available && !PowerSettings.busy

    function delays(current, never) {
        const values = [60, 300, 600, 900, 1800, 3600]
        if (current > 0 && !values.includes(current))
            values.push(current)
        return values.sort((a, b) => a - b).map(value => ({ id: String(value), label: minutes(value) }))
            .concat(never ? [{ id: "0", label: qsTr("jamais") }] : [])
    }

    readonly property var screen: {
        const delay = policy.displayDelay ?? -1
        return {
            text: !PowerControl.batteryAvailable ? qsTr("L’écran {off}.")
                : PowerSettings.editedProfile === "AC" ? qsTr("Sur secteur, l’écran {off}.")
                : PowerSettings.editedProfile === "Battery" ? qsTr("Sur batterie, l’écran {off}.")
                : qsTr("Batterie faible, l’écran {off}."),
            words: { off: {
                label: delay === 0 ? qsTr("ne s’éteint jamais")
                    : delay < 0 ? qsTr("s’éteint au délai habituel") : qsTr("s’éteint après %1").arg(minutes(delay)),
                selected: delay, choices: delays(delay, true), enabled: powerReady,
                choose: id => PowerSettings.setDelay("display", Number(id)),
            } },
        }
    }
    readonly property var idle: {
        const action = policy.sleepAction ?? -1
        const delay = policy.sleepDelay ?? -1
        const labels = { "-1": qsTr("fait comme d’habitude"), 0: qsTr("reste allumé"), 1: qsTr("se met en veille"),
                         2: qsTr("hiberne"), 8: qsTr("s’éteint") }
        const offered = [0].concat(PowerControl.canSuspend ? [1] : [], PowerSettings.canHibernate ? [2] : [], [8])
        const what = {
            label: labels[action] ?? qsTr("suit une autre règle"), selected: action, enabled: powerReady,
            choices: offered.map(id => ({ id: String(id), label: labels[id] })),
            choose: id => PowerSettings.setAction("sleep", Number(id)),
        }
        return {
            text: action > 0 && delay > 0 ? qsTr("Sans activité, l’ordinateur {what} au bout de {delay}.")
                : qsTr("Sans activité, l’ordinateur {what}."),
            words: { what: what, delay: {
                label: minutes(delay), selected: delay, choices: delays(delay, false), enabled: powerReady,
                choose: id => PowerSettings.setDelay("sleep", Number(id)),
            } },
        }
    }
    readonly property var lid: {
        const action = policy.lidAction ?? -1
        const labels = { "-1": qsTr("fait comme d’habitude"), 0: qsTr("continue"), 1: qsTr("se met en veille"),
                         2: qsTr("hiberne"), 8: qsTr("s’éteint"), 32: qsTr("se verrouille"), 64: qsTr("éteint l’écran") }
        const offered = [0, 32, 64].concat(PowerControl.canSuspend ? [1] : [], PowerSettings.canHibernate ? [2] : [])
        return {
            text: qsTr("Quand on ferme le capot, il {lid}."),
            words: { lid: {
                label: labels[action] ?? qsTr("suit une autre règle"), selected: action, enabled: powerReady,
                choices: offered.map(id => ({ id: String(id), label: labels[id] })),
                choose: id => PowerSettings.setAction("lid", Number(id)),
            } },
        }
    }
    readonly property var night: {
        const mode = NightLightSettings.active ? NightLightSettings.mode : "off"
        return {
            text: qsTr("La veilleuse {night}."),
            words: { night: {
                label: mode === "off" ? qsTr("est éteinte") : mode === "Constant" ? qsTr("reste allumée")
                    : mode === "Times" ? qsTr("s’allume à %1").arg(NightLightSettings.eveningBegin)
                    : qsTr("s’allume au coucher du soleil"),
                selected: mode,
                choices: choices({ Automatic: qsTr("au coucher du soleil"),
                    Times: qsTr("à %1").arg(NightLightSettings.eveningBegin),
                    Constant: qsTr("toujours"), off: qsTr("jamais") }),
                choose: id => {
                    if (id !== "off")
                        NightLightSettings.setMode(id)
                    NightLightSettings.setActive(id !== "off")
                },
            } },
        }
    }

    // ------------------------------------------------------------
    // Son
    // ------------------------------------------------------------

    // « Navi 48 … Digital Stereo (HDMI) [VG249QE5A] » : l'écran suffit ; la
    // liste des choix garde les noms entiers
    function shortName(device) {
        return device.match(/\[(.+)\]\s*$/)?.[1] ?? device
    }

    readonly property var sound: {
        const output = AudioSettings.output
        const devices = output.devices ?? []
        const volume = output.muted ? -1 : Math.round(output.volume ?? 0)
        const steps = [20, 40, 60, 80, 100].map(step => ({ id: String(step), label: step + " %" }))
        return {
            text: volume < 0 ? qsTr("Le son sort par {out}, mais il est {volume}.") : qsTr("Le son sort par {out}, à {volume}."),
            words: {
                out: {
                    label: shortName(devices.find(device => device.id === output.activeDevice)?.label ?? qsTr("la sortie habituelle")),
                    selected: output.activeDevice ?? "", choices: devices, enabled: !AudioSettings.busy,
                    choose: id => AudioSettings.selectDevice(false, id),
                },
                volume: {
                    label: volume < 0 ? qsTr("coupé") : volume + " %", selected: volume, enabled: !AudioSettings.busy,
                    choices: steps.concat([{ id: "-1", label: qsTr("coupé") }]),
                    choose: id => {
                        if (Number(id) >= 0)
                            AudioSettings.setVolume(false, Number(id))
                        AudioSettings.setMuted(false, Number(id) < 0)
                    },
                },
            },
        }
    }

    // ------------------------------------------------------------
    // Connexions
    // ------------------------------------------------------------

    readonly property bool wifi: NetworkControl.wifiAvailable && WifiNetworks.available
    readonly property var network: {
        if (!wifi) {
            return {
                text: NetworkControl.networkConnected ? qsTr("Internet passe par {link}.") : qsTr("L’ordinateur {link}."),
                words: { link: {
                    label: NetworkControl.networkConnected ? qsTr("le câble") : qsTr("n’est pas connecté"),
                    go: () => page.asked("network"),
                } },
            }
        }
        const near = WifiNetworks.networks.slice(0, 8)
        return {
            text: qsTr("Le Wi-Fi {wifi}."),
            words: { wifi: {
                label: !NetworkControl.wifiEnabled ? qsTr("est éteint")
                    : WifiNetworks.connectingSsid !== "" ? qsTr("rejoint %1…").arg(WifiNetworks.connectingSsid)
                    : NetworkControl.ssid !== "" ? qsTr("est sur %1").arg(NetworkControl.ssid) : qsTr("cherche un réseau"),
                selected: "",
                choices: (NetworkControl.wifiEnabled
                    ? near.map(one => ({ id: "ssid:" + one.ssid, label: one.ssid, on: one.active }))
                    : [{ id: "on", label: qsTr("allumé") }]).concat([{ id: "off", label: qsTr("éteint"), on: !NetworkControl.wifiEnabled }]),
                choose: id => {
                    if (id === "on" || id === "off") {
                        NetworkControl.setWifiEnabled(id === "on")
                        return
                    }
                    const one = near.find(one => "ssid:" + one.ssid === id)
                    // Un mot de passe à taper : la page Réseau sait le demander
                    if (one.known || !one.secured)
                        WifiNetworks.connectTo(one.ssid)
                    else
                        page.asked("network")
                },
            } },
        }
    }
    readonly property var bluetooth: {
        const paired = BluetoothControl.bluetoothDevices.filter(device => device.paired)
        const linked = paired.filter(device => device.connected)
        const on = BluetoothControl.bluetoothEnabled
        return {
            text: qsTr("Le Bluetooth {bluetooth}."),
            words: { bluetooth: {
                label: !on ? qsTr("est éteint")
                    : linked.length > 0 ? qsTr("est relié à %1").arg(linked.map(device => device.name).join(", "))
                    : qsTr("est allumé"),
                selected: on ? "on" : "off",
                choices: [{ id: "on", label: qsTr("allumé") }, { id: "off", label: qsTr("éteint") }]
                    .concat(on ? paired.map(device => ({ id: device.address, label: device.name, on: device.connected })) : []),
                choose: id => {
                    if (id === "on" || id === "off")
                        BluetoothControl.setBluetoothEnabled(id === "on")
                    else if (linked.some(device => device.address === id))
                        BluetoothControl.disconnectBluetoothDevice(id)
                    else
                        BluetoothControl.connectBluetoothDevice(id)
                },
            } },
        }
    }

    // ------------------------------------------------------------
    // Le reste
    // ------------------------------------------------------------

    readonly property var notifications: ({
        text: qsTr("Les notifications {pass}."),
        words: { pass: {
            label: ThemeManager.doNotDisturb ? qsTr("se taisent") : qsTr("passent"),
            selected: ThemeManager.doNotDisturb ? "no" : "yes",
            choices: choices({ yes: qsTr("passent"), no: qsTr("se taisent") }),
            choose: id => ThemeManager.doNotDisturb = id === "no",
        } },
    })
    readonly property var language: ({
        text: qsTr("Nashi parle {language}."),
        words: { language: {
            label: RegionSettings.nashiLanguage === "" ? qsTr("la langue du système")
                : (RegionSettings.nashiLanguages.find(one => one.id === RegionSettings.nashiLanguage)?.label ?? "").toLowerCase(),
            selected: RegionSettings.nashiLanguage, choices: RegionSettings.nashiLanguages,
            choose: id => RegionSettings.setNashiLanguage(id),
        } },
    })

    readonly property var bands: [
        { title: qsTr("apparence"), sentences: ["look", "size"], pages: ["appearance", "desktop", "windows", "accessibility"] },
        { title: qsTr("écran et énergie"),
          sentences: (PowerSettings.available ? ["screen", "idle"].concat(PowerSettings.lidPresent ? ["lid"] : []) : [])
              .concat(NightLightSettings.available ? ["night"] : []),
          pages: ["display", "power"] },
        { title: qsTr("son"), sentences: AudioSettings.available ? ["sound"] : [], pages: ["sound"] },
        { title: qsTr("connexions"),
          sentences: (NetworkControl.networkAvailable ? ["network"] : []).concat(BluetoothControl.bluetoothAvailable ? ["bluetooth"] : []),
          pages: ["network", "bluetooth", "web"] },
        { title: qsTr("le reste"), sentences: ["notifications", "language"],
          pages: ["notifications", "region", "keyboard", "shortcuts", "printers", "airi", "memory", "permissions",
                  "account", "startup", "default-apps", "updates", "about"] },
    ]

    function shownIn(band) {
        const query = TextFold.fold(filter.trim())
        if (query === "")
            return band.sentences
        return band.sentences.filter(name => {
            const said = page[name]
            const plain = said.text.replace(/\{(\w+)\}/g, (all, key) => said.words[key]?.label ?? "")
            return TextFold.fold(band.title + " " + plain).includes(query)
        })
    }

    // La page Énergie peut montrer un autre profil : ici, celui du moment
    Component.onCompleted: {
        if (PowerSettings.activeProfile !== "" && PowerSettings.editedProfile !== PowerSettings.activeProfile)
            PowerSettings.editProfile(PowerSettings.activeProfile)
    }

    Connections { target: PowerSettings; function onFailed(message) { page.failed(message) } }
    Connections { target: AudioSettings; function onFailed(message) { page.failed(message) } }
    Connections { target: RegionSettings; function onFailed(message) { page.failed(message) } }
    Connections { target: WifiNetworks; function onErrorOccurred(message) { page.failed(message) } }
    Connections { target: BluetoothControl; function onErrorOccurred(message) { page.failed(message) } }

    // La phrase dont un mot est ouvert : une seule à la fois
    property Item openOne: null

    Repeater {
        // Le nombre seul : une valeur qui change ne refait pas la page
        model: page.bands.length

        delegate: Item {
            id: section

            required property int index
            readonly property var band: page.bands[index]
            readonly property var shown: page.shownIn(band)

            visible: page.filter.trim() === "" || shown.length > 0
            width: page.width
            height: visible ? note.room + lines.height + 32 : 0

            NMarginNote {
                id: note
                y: aside ? Theme.scaled(9) : 0
                text: section.band.title
            }

            Column {
                id: lines

                y: note.room
                width: parent.width

                Repeater {
                    model: section.band.sentences

                    delegate: SettingSentence {
                        id: said

                        required property string modelData

                        visible: section.shown.includes(modelData)
                        text: page[modelData].text
                        words: page[modelData].words
                        onOpened: {
                            if (page.openOne && page.openOne !== said)
                                page.openOne.openWord = ""
                            page.openOne = said
                        }
                    }
                }

                // Les pages, pour ce qu'une phrase ne sait pas dire
                Flow {
                    visible: page.filter.trim() === ""
                    width: parent.width
                    topPadding: 6
                    spacing: 18

                    Repeater {
                        model: page.filter.trim() === "" ? section.band.pages : []

                        delegate: Text {
                            id: link

                            required property string modelData
                            readonly property var entry: page.entries.find(entry => entry.id === modelData)

                            // Un nom propre garde sa majuscule
                            text: ["airi", "bluetooth"].includes(modelData) ? entry.title : entry.title.toLowerCase()
                            color: press.lit ? Theme.textColor : Theme.mutedTextColor
                            font.pixelSize: Theme.fontBody

                            NPress {
                                id: press
                                name: link.entry.title + ". " + link.entry.summary
                                onClicked: page.asked(link.modelData)
                            }
                        }
                    }
                }
            }
        }
    }
}
