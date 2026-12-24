pragma ComponentBehavior: Bound

import QtQuick
import NashiKit

// Le haut des mises à jour (design/Nashi_mises_a_jour.html) : où on en est,
// comment ça s'est fini, et ce que le système attend. Les logiciels suivent,
// dans la liste.
Column {
    id: header

    required property var store
    // Les logiciels à mettre à jour, sous cet en-tête
    property int count: 0

    readonly property var system: store.systemUpdate
    readonly property bool running: system.state !== ""
    readonly property bool working: running && system.state !== "asking"
    readonly property var outcome: store.outcome
    readonly property bool finished: !running && outcome.ok !== undefined
    readonly property bool nothing: !running && !finished && !store.busy && !store.checking && store.totalUpdates === 0
    readonly property var rows: store.revision >= 0 ? store.systemRows() : []
    property bool namesShown: false

    signal failed()

    spacing: 0

    // ---------- Une phrase, et ce qu'on peut faire ----------
    Text {
        width: parent.width
        visible: header.finished || header.nothing
        bottomPadding: 8
        wrapMode: Text.WordWrap
        textFormat: Text.PlainText
        text: header.finished
            ? (!header.outcome.ok ? (header.outcome.untouched ? qsTr("Le système attend une réponse.") : qsTr("La mise à jour n’est pas allée au bout."))
                : header.outcome.restart === "reboot" ? qsTr("C’est à jour. Redémarre quand tu veux.")
                : header.outcome.restart === "session" ? qsTr("C’est à jour. Reconnecte-toi quand tu veux.")
                : qsTr("C’est à jour."))
            : header.store.systemUpdates < 0 ? qsTr("Les dépôts n’ont pas répondu.")
            : qsTr("Tout est à jour.")
        color: Theme.textColor
        font.pixelSize: Theme.scaled(24)
        font.weight: Font.Light
    }
    Text {
        width: Math.min(parent.width, 640)
        visible: header.finished && text !== ""
        bottomPadding: 14
        wrapMode: Text.WordWrap
        textFormat: Text.PlainText
        lineHeight: 1.25
        text: !header.finished ? ""
            : !header.outcome.ok ? header.outcome.error + (header.outcome.untouched ? " " + qsTr("Rien n’a été installé.") : "")
            : header.outcome.kernel ? qsTr("Le nouveau noyau servira au prochain démarrage. D’ici là, un appareil jamais branché pourrait ne pas être reconnu.")
            : header.outcome.restart === "reboot" ? qsTr("Des parties profondes du système ont changé : elles serviront au prochain démarrage.")
            : header.outcome.restart === "session" ? qsTr("Le bureau a changé : sa nouvelle version arrive à la prochaine connexion.")
            : qsTr("%n paquet(s) du système mis à jour.", "", header.outcome.count)
        color: Theme.mutedTextColor
        font.pixelSize: Theme.fontBody
    }
    Row {
        visible: header.finished || header.nothing
        spacing: 26
        bottomPadding: 10

        StoreWord {
            visible: header.finished && header.outcome.restart !== ""
            primary: true
            text: header.outcome.restart === "reboot" ? qsTr("redémarrer") : qsTr("fermer la session")
            font.pixelSize: Theme.fontBody
            onClicked: header.store.endSession(header.outcome.restart === "reboot" ? "reboot" : "logout")
        }
        StoreWord {
            visible: header.finished && !header.outcome.ok
            primary: true
            text: qsTr("répondre dans le terminal")
            font.pixelSize: Theme.fontBody
            onClicked: header.store.updateInTerminal()
        }
        StoreWord {
            visible: header.finished
            text: header.outcome.ok && header.outcome.restart === "" ? qsTr("d’accord") : qsTr("plus tard")
            font.pixelSize: Theme.fontBody
            onClicked: header.store.dismissOutcome()
        }
        StoreWord {
            visible: header.nothing
            text: qsTr("regarder maintenant")
            font.pixelSize: Theme.fontBody
            onClicked: header.store.checkUpdates()
        }
    }

    // ---------- Où on en est ----------
    Row {
        visible: !header.finished && !header.nothing
        spacing: 0
        bottomPadding: 6

        Text {
            textFormat: Text.PlainText
            text: {
                const s = header.system
                if (s.state === "asking")
                    return qsTr("Ton mot de passe est demandé.")
                if (s.state === "download") {
                    if (s.stopping)
                        return qsTr("J’arrête…")
                    if (s.total === 0)
                        return qsTr("Je prépare…") + "  "
                    return [qsTr("Téléchargement"), qsTr("%1 sur %2").arg(s.done).arg(s.total), s.size, ""]
                        .filter((x, i) => x !== "" || i === 3).join(" · ")
                }
                if (s.state === "finishing")
                    return qsTr("Dernières étapes. N’éteins pas l’ordinateur.")
                if (s.state === "install")
                    return (s.done > 0 ? qsTr("%1 sur %2").arg(s.done).arg(s.total) + " · " : "")
                        + qsTr("tu peux fermer le Store, ça continue. N’éteins pas l’ordinateur.")
                if (header.store.busy)
                    return qsTr("Les logiciels se mettent à jour.")
                if (header.store.totalUpdates === 0)
                    return qsTr("Je regarde…")
                return [qsTr("%n mise(s) à jour", "", header.store.totalUpdates), header.store.updateSize, ""]
                    .filter((x, i) => x !== "" || i === 2).join(" · ")
            }
            color: Theme.mutedTextColor
            font.pixelSize: Theme.scaled(17)
            font.weight: Font.Light
        }
        StoreWord {
            visible: header.system.stoppable === true
            text: qsTr("arrêter")
            onClicked: header.store.stopSystemUpdate()
        }
        StoreWord {
            visible: !header.running && !header.store.busy && header.store.totalUpdates > 0
            text: qsTr("tout mettre à jour")
            onClicked: {
                if (!header.store.updateEverything())
                    header.failed()
            }
        }
    }
    // L'avancement de tout le système
    Item {
        width: parent.width
        height: 1
        visible: header.working

        Rectangle {
            width: header.system.fraction >= 0 ? parent.width * Math.min(1, header.system.fraction) : parent.width * 0.18
            height: 1
            color: Theme.accentColor

            Behavior on width {
                NumberAnimation { duration: Theme.motionNormal }
            }
        }
    }

    // ---------- Le système ----------
    StoreHeading {
        visible: header.rows.length > 0
        text: qsTr("le système")
    }
    Repeater {
        model: header.rows

        delegate: StoreRow {
            required property var modelData

            width: header.width
            name: modelData.name
            kind: modelData.kind
            info: modelData.info
            accentInfo: modelData.busy
            busy: modelData.busy
            progress: modelData.busy ? modelData.progress : -1
            verbs: modelData.id === "other" ? [{ label: header.namesShown ? qsTr("cacher") : qsTr("voir"), act: "names" }] : []
            onOpened: if (modelData.id === "other") header.namesShown = !header.namesShown
            onVerb: header.namesShown = !header.namesShown
        }
    }
    Text {
        width: parent.width
        visible: header.namesShown && header.rows.length > 0 && text !== ""
        topPadding: 10
        wrapMode: Text.WordWrap
        textFormat: Text.PlainText
        lineHeight: 1.25
        text: (header.rows.find(row => row.id === "other")?.names ?? []).join(", ")
        color: Theme.mutedTextColor
        font.pixelSize: Theme.fontSmall
    }

    StoreHeading {
        visible: header.count > 0
        text: qsTr("les logiciels")
    }
}
