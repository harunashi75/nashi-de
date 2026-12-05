pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit
import NashiFiles

// Questions posées pendant un transfert : nom déjà pris ou élément en erreur.
// Une réponse par question, toujours transmise à KIO, même avec Échap.
NDialog {
    id: dialog

    readonly property var question: FileActions.conflicts.current
    readonly property bool renameQuestion: question.kind === "rename"
    readonly property bool folders: !!question.sourceIsDir && !!question.destIsDir
    readonly property bool applyToAll: allSwitch.checked && !!question.multiple
    readonly property string typedName: nameField.text.trim()
    readonly property bool nameValid: applyToAll || (typedName !== "" && typedName !== "." && typedName !== ".."
        && !typedName.includes("/") && typedName !== question.name)

    function answer(choice) {
        FileActions.conflicts.resolve(choice, applyToAll, typedName)
    }

    function prepare() {
        allSwitch.checked = false
        nameField.text = question.suggestedName ?? ""
    }

    anchors.centerIn: parent
    width: Math.min(parent.width - 28, 470)
    modal: true
    closePolicy: Popup.CloseOnEscape
    title: !renameQuestion ? qsTr("Problème pendant le transfert")
        : question.itself ? qsTr("Source et destination identiques")
        : question.destIsDir ? qsTr("Ce dossier existe déjà")
        : qsTr("Ce fichier existe déjà")

    // Les propriétés dérivées ne sont pas encore recalculées ici : lire la question.
    onQuestionChanged: {
        if (question.kind !== undefined) {
            prepare()
            if (!visible)
                open()
        } else if (visible) {
            close()
        }
    }
    // Une réponse fait passer à la question suivante sans fermer : fermer
    // avec une question en attente (Échap) revient à annuler le transfert.
    onClosed: {
        if (FileActions.conflicts.current.kind !== undefined)
            FileActions.conflicts.resolve("cancel", false)
    }
    onOpened: {
        const current = FileActions.conflicts.current
        if (current.kind === "rename" && current.canRename) {
            nameField.forceActiveFocus()
            // Sélectionner le nom sans l’extension, comme pour renommer
            const dot = nameField.text.lastIndexOf(".")
            nameField.select(0, dot > 0 ? dot : nameField.text.length)
        } else {
            skipButton.forceActiveFocus()
        }
    }

    contentItem: ColumnLayout {
        spacing: 12

        Text {
            Layout.fillWidth: true
            textFormat: Text.PlainText
            text: !dialog.renameQuestion ? (dialog.question.message ?? "")
                : dialog.question.itself
                    ? qsTr("« %1 » ne peut pas être copié sur lui-même.").arg(dialog.question.name ?? "")
                    : qsTr("« %1 » existe déjà dans « %2 ».").arg(dialog.question.name ?? "").arg(dialog.question.folder ?? "")
            color: Theme.textColor
            wrapMode: Text.Wrap
        }

        // Comparaison des deux éléments
        Rectangle {
            Layout.fillWidth: true
            visible: dialog.renameQuestion && !dialog.question.itself
                && (dialog.question.destDate || dialog.question.sourceDate || dialog.question.destSize || dialog.question.sourceSize)
            implicitHeight: comparison.implicitHeight + 20
            radius: Theme.radiusControl
            color: Theme.surfaceColor

            GridLayout {
                id: comparison

                anchors.fill: parent
                anchors.margins: 10
                columns: 2
                columnSpacing: 14
                rowSpacing: 6

                Repeater {
                    model: [
                        { label: qsTr("Existant"), size: dialog.question.destSize, date: dialog.question.destDate, newer: dialog.question.destNewer },
                        { label: qsTr("Nouveau"), size: dialog.question.sourceSize, date: dialog.question.sourceDate, newer: dialog.question.sourceNewer },
                    ]

                    delegate: RowLayout {
                        id: entry

                        required property var modelData

                        Layout.columnSpan: 2
                        Layout.fillWidth: true
                        spacing: 14

                        Text {
                            Layout.preferredWidth: 62
                            text: entry.modelData.label
                            color: Theme.mutedTextColor
                            font.pixelSize: 12
                        }
                        Text {
                            Layout.fillWidth: true
                            textFormat: Text.PlainText
                            text: [entry.modelData.size, entry.modelData.date].filter(value => !!value).join(" · ")
                                + (entry.modelData.newer ? qsTr(" · plus récent") : "")
                            color: Theme.textColor
                            font.pixelSize: 12
                            font.weight: entry.modelData.newer ? Font.DemiBold : Font.Normal
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: dialog.renameQuestion && !!dialog.question.canRename
            spacing: 6

            Text {
                text: qsTr("Nouveau nom")
                color: Theme.mutedTextColor
                font.pixelSize: 12
            }
            NTextField {
                id: nameField

                Layout.fillWidth: true
                enabled: !dialog.applyToAll
                placeholderText: qsTr("Nom")
                Accessible.name: qsTr("Nouveau nom")
                onAccepted: {
                    if (dialog.nameValid)
                        dialog.answer("rename")
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            visible: !!dialog.question.multiple
            implicitHeight: allRow.implicitHeight + 16
            radius: Theme.radiusControl
            color: Theme.surfaceColor

            RowLayout {
                id: allRow

                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                spacing: 12

                Text {
                    Layout.fillWidth: true
                    text: dialog.renameQuestion ? qsTr("Appliquer aux autres conflits")
                                                : qsTr("Appliquer aux autres erreurs")
                    color: Theme.textColor
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
                NSwitch {
                    id: allSwitch

                    Accessible.name: qsTr("Appliquer à tous")
                    onToggled: value => checked = value
                }
            }
        }
    }

    footer: Flow {
        padding: 16
        topPadding: 0
        spacing: 8
        layoutDirection: Qt.RightToLeft

        NButton {
            visible: dialog.renameQuestion && !!dialog.question.canRename
            primary: true
            enabled: dialog.nameValid
            text: dialog.applyToAll ? qsTr("Renommer tout") : qsTr("Renommer")
            onClicked: dialog.answer("rename")
        }
        NButton {
            visible: dialog.renameQuestion && !!dialog.question.canOverwrite
            text: dialog.folders ? qsTr("Fusionner") : qsTr("Remplacer")
            onClicked: dialog.answer("overwrite")
        }
        NButton {
            visible: !!dialog.question.canResume
            text: qsTr("Reprendre")
            onClicked: dialog.answer("resume")
        }
        NButton {
            visible: !!dialog.question.canReplaceChars
            text: qsTr("Remplacer les caractères")
            onClicked: dialog.answer("replaceChars")
        }
        NButton {
            visible: !!dialog.question.canRetry
            primary: !dialog.renameQuestion
            text: qsTr("Réessayer")
            onClicked: dialog.answer("retry")
        }
        NButton {
            id: skipButton

            visible: !!dialog.question.canSkip
            text: qsTr("Ignorer")
            onClicked: dialog.answer("skip")
        }
        NButton {
            text: qsTr("Annuler")
            onClicked: dialog.answer("cancel")
        }
    }
}
