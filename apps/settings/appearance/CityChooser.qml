pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import NashiKit
import NashiSettings

// La ville de la météo et du soleil. Rien ne part sur Internet avant qu'on
// en cherche une ; sans ville, le bureau n'écrit pas la météo.
ColumnLayout {
    id: chooser

    property bool searching: false

    function open() {
        searching = true
        field.forceActiveFocus()
    }

    function close() {
        searching = false
        field.clear()
        cities.clear()
    }

    spacing: 4

    CitySearch { id: cities }

    SettingRow {
        title: ThemeManager.city !== "" ? ThemeManager.city : qsTr("Aucune ville choisie")
        description: ThemeManager.city !== ""
            ? qsTr("La température et le temps s’écrivent sous la date. Données : Open-Meteo.com, qui reçoit la position de la ville à dix kilomètres près.")
            : qsTr("Choisis une ville pour voir la météo sous la date et un ciel qui la suit. Les données viennent d’Open-Meteo.com ; sans ville, rien n’est demandé.")

        Row {
            NButton {
                visible: !chooser.searching
                text: ThemeManager.city !== "" ? qsTr("changer") : qsTr("choisir une ville")
                onClicked: chooser.open()
            }
            NButton {
                visible: !chooser.searching && ThemeManager.city !== ""
                text: qsTr("retirer")
                onClicked: ThemeManager.clearPlace()
            }
            NButton {
                visible: chooser.searching
                text: qsTr("annuler")
                onClicked: chooser.close()
            }
        }
    }

    RowLayout {
        visible: chooser.searching
        Layout.fillWidth: true
        spacing: 10

        NTextField {
            id: field

            Layout.fillWidth: true
            placeholderText: qsTr("Nom de la ville, puis Entrée")
            Accessible.name: qsTr("Nom de la ville")
            onAccepted: cities.search(text)
            Keys.onEscapePressed: chooser.close()
        }
        NButton {
            text: qsTr("chercher")
            enabled: field.text.trim() !== "" && !cities.busy
            onClicked: cities.search(field.text)
        }
    }

    Text {
        visible: chooser.searching && text !== ""
        Layout.fillWidth: true
        text: cities.busy ? qsTr("Je cherche…") : cities.message
        color: Theme.mutedTextColor
        font.pixelSize: Theme.scaled(13)
        wrapMode: Text.WordWrap
    }

    Repeater {
        model: chooser.searching ? cities.results : []

        delegate: Item {
            id: city

            required property var modelData

            Layout.fillWidth: true
            implicitHeight: 36

            Row {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 10

                Text {
                    text: city.modelData.name
                    color: press.lit ? Theme.accentTextColor : Theme.textColor
                    font.pixelSize: Theme.scaled(15)
                }
                Text {
                    anchors.baseline: parent.children[0].baseline
                    text: city.modelData.region
                    color: Theme.subtleTextColor
                    font.pixelSize: Theme.scaled(13)
                }
            }

            NPress {
                id: press
                name: city.modelData.name + ", " + city.modelData.region
                onClicked: {
                    const chosen = city.modelData
                    chooser.close()
                    ThemeManager.setPlace(chosen.name, chosen.latitude, chosen.longitude)
                }
            }
        }
    }
}
