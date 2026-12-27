import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiInstall

// Essayer Nashi OS depuis la clé, ou l'installer
ColumnLayout {
    id: page

    signal tried()
    signal installed()

    component Way: Column {
        id: way

        property string title: ""
        property string note: ""
        signal picked()

        Layout.alignment: Qt.AlignHCenter
        spacing: 2
        opacity: enabled ? 1 : Theme.disabledOpacity

        Text {
            id: wayTitle
            anchors.horizontalCenter: parent.horizontalCenter
            text: way.title
            color: wayPress.lit ? Theme.textColor : Theme.mutedTextColor
            font.pixelSize: Theme.scaled(20)
            Behavior on color { ColorAnimation { duration: Theme.motionFast } }

            NPress {
                id: wayPress
                name: way.title + " " + way.note
                reach: 10
                onClicked: way.picked()
            }
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: way.note
            color: Theme.subtleTextColor
            font.pixelSize: Theme.scaled(13)
        }
    }

    spacing: 28

    Way {
        Layout.topMargin: 14
        title: qsTr("essayer d’abord")
        note: qsTr("depuis la clé, sans rien changer")
        onPicked: page.tried()
    }
    Way {
        enabled: Installer.uefi
        title: qsTr("installer Nashi OS")
        note: qsTr("sur cet ordinateur")
        onPicked: page.installed()
    }

    Item { Layout.fillHeight: true }
}
