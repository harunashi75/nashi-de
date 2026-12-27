import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiInstall

// L'installation : un trait de lumière, et quelques mots
ColumnLayout {
    id: page

    property bool failed: false

    property bool updating: false

    // La part du travail déjà faite : la copie en occupe l'essentiel, avec la
    // mise à jour quand elle est demandée
    readonly property real share: {
        if (Installer.finished)
            return 1
        const order = ["check", "partition", "format", "copy", "system", "user", "update", "boot", "finish"]
        const copied = updating ? 0.45 : 0.76
        const index = order.indexOf(Installer.step)
        if (index < 3)
            return Math.max(0, index) * 0.02
        if (index === 3)
            return 0.06 + Installer.progress / 100 * (copied - 0.06)
        if (index < 6)
            return copied + (index - 4) * 0.04
        if (index === 6)
            return copied + 0.08 + Installer.progress / 100 * (0.80 - copied)
        return 0.88 + (index - 7) * 0.06
    }

    // Pendant la copie : quelques mots sur ce qui attend
    readonly property var tips: [
        qsTr("Écris ce que tu veux dans la ligne en bas : « ouvre le terminal », « accent yuzu »…"),
        qsTr("Le fond respire avec toi. Il se tait quand tu travailles."),
        qsTr("Une clé USB ? Dis-moi « éjecte la clé »."),
        qsTr("Tes notifications, c’est moi qui te les dirai."),
        qsTr("Clic droit sur n’importe quoi : ses verbes, rien de plus.")
    ]
    property int tip: 0
    Timer {
        interval: 7000
        repeat: true
        running: page.visible && !page.failed
        onTriggered: page.tip = (page.tip + 1) % page.tips.length
    }

    spacing: 0

    Rectangle {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: 8
        visible: !page.failed
        implicitWidth: 420
        implicitHeight: 1
        color: Theme.lineColor

        Rectangle {
            width: parent.width * page.share
            height: 1
            color: Theme.accentColor

            Behavior on width {
                NumberAnimation { duration: Theme.motionSlow }
            }

            // Une lueur au bout du trait
            Rectangle {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                width: 12
                height: 3
                radius: 1.5
                color: Theme.accentColor
                opacity: 0.45
            }
        }
    }

    Text {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: 10
        visible: !page.failed
        text: qsTr("%1 %").arg(Math.round(page.share * 100))
        color: Theme.subtleTextColor
        font.pixelSize: Theme.scaled(13)
    }

    Text {
        id: tipText

        Layout.fillWidth: true
        Layout.topMargin: 42
        horizontalAlignment: Text.AlignHCenter
        visible: !page.failed
        textFormat: Text.PlainText
        text: page.tips[page.tip]
        color: Theme.subtleTextColor
        font.pixelSize: Theme.scaled(14)
        wrapMode: Text.WordWrap
    }

    Text {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignHCenter
        visible: page.failed && Installer.errorDetail !== ""
        textFormat: Text.PlainText
        text: qsTr("Détail : %1").arg(Installer.errorDetail)
        color: Theme.mutedTextColor
        font.pixelSize: Theme.scaled(13)
        wrapMode: Text.WordWrap
    }
    Text {
        Layout.fillWidth: true
        Layout.topMargin: 6
        horizontalAlignment: Text.AlignHCenter
        visible: page.failed && Installer.errorCode !== "auth"
        textFormat: Text.PlainText
        text: qsTr("Le journal complet est dans %1.").arg(Installer.logPath)
        color: Theme.subtleTextColor
        font.pixelSize: Theme.scaled(13)
        wrapMode: Text.WordWrap
    }

    Item { Layout.fillHeight: true }
}
