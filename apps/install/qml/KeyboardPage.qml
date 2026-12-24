import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiInstall

// La disposition du clavier, et sa variante
ColumnLayout {
    id: page

    required property InstallChoices choices

    function showCurrent() {
        layoutList.showCurrent()
    }

    spacing: 14

    ChoiceList {
        id: layoutList

        Layout.fillWidth: true
        Layout.fillHeight: true
        choices: Installer.layouts
        currentId: page.choices.layout
        placeholder: qsTr("une autre disposition…")
        onChosen: id => {
            page.choices.layout = id
            page.choices.variant = ""
        }
    }

    RowLayout {
        Layout.alignment: Qt.AlignHCenter
        Layout.fillWidth: false
        Layout.preferredWidth: 360
        spacing: 14

        Text {
            text: qsTr("variante")
            color: Theme.subtleTextColor
            font.pixelSize: Theme.scaled(13)
        }

        NComboBox {
            Layout.fillWidth: true
            model: Installer.variants(page.choices.layout)
            textRole: "label"
            valueRole: "id"
            currentIndex: Math.max(0, model.findIndex(entry => entry.id === page.choices.variant))
            Accessible.name: qsTr("Variante du clavier")
            onActivated: index => page.choices.variant = model[index].id
        }
    }
}
