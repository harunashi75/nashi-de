pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import NashiKit
import NashiUI

Rectangle {
    id: calendar

    signal closeRequested()

    readonly property string calendarApp: ["org.nashi.Calendar", "org.kde.korganizer", "org.gnome.Calendar"]
        .find(id => AppListModel.appByDesktopId(id).name !== undefined) || ""
    property date today: new Date()
    property date month: new Date(today.getFullYear(), today.getMonth(), 1)
    readonly property var locale: Qt.locale()
    readonly property int firstDay: (month.getDay() + 6) % 7
    readonly property int monthLength: new Date(month.getFullYear(), month.getMonth() + 1, 0).getDate()
    readonly property bool currentMonth: today.getMonth() === month.getMonth()
        && today.getFullYear() === month.getFullYear()

    implicitWidth: 340
    implicitHeight: contents.implicitHeight + 40
    radius: 28
    color: Theme.panelColor
    border.color: Theme.borderColor
    border.width: 1

    function shiftMonth(offset) {
        month = new Date(month.getFullYear(), month.getMonth() + offset, 1)
    }

    MouseArea { anchors.fill: parent }

    ColumnLayout {
        id: contents

        anchors.fill: parent
        anchors.margins: 20
        spacing: 12

        RowLayout {
            Layout.fillWidth: true

            ShellButton {
                text: "‹"
                Accessible.name: qsTr("Mois précédent")
                onClicked: calendar.shiftMonth(-1)
            }

            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: calendar.month.toLocaleDateString(calendar.locale, qsTr("MMMM yyyy"))
                color: Theme.textColor
                font.pixelSize: 15
                font.weight: Font.DemiBold
            }

            ShellButton {
                text: "›"
                Accessible.name: qsTr("Mois suivant")
                onClicked: calendar.shiftMonth(1)
            }
        }

        GridLayout {
            Layout.fillWidth: true
            columns: 7
            columnSpacing: 4
            rowSpacing: 4
            uniformCellWidths: true

            Repeater {
                // Lundi d'abord, initiales de la langue du système
                model: [1, 2, 3, 4, 5, 6, 0].map(day => calendar.locale.dayName(day, Locale.NarrowFormat))
                delegate: Text {
                    required property string modelData
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: modelData
                    color: Theme.mutedTextColor
                    font.pixelSize: 12
                }
            }

            Repeater {
                model: calendar.firstDay + calendar.monthLength

                delegate: Rectangle {
                    required property int index
                    readonly property int day: index - calendar.firstDay + 1
                    readonly property bool highlighted: calendar.currentMonth && day === calendar.today.getDate()

                    Layout.fillWidth: true
                    Layout.preferredHeight: 29
                    radius: 12
                    color: highlighted ? Theme.accentColor : "transparent"

                    Text {
                        anchors.centerIn: parent
                        text: parent.day > 0 && parent.day <= calendar.monthLength ? parent.day : ""
                        color: parent.highlighted ? Theme.inkColor : Theme.textColor
                        font.pixelSize: 12
                        font.bold: parent.highlighted
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true

            ShellButton {
                text: qsTr("Aujourd’hui")
                onClicked: {
                    calendar.today = new Date()
                    calendar.month = new Date(calendar.today.getFullYear(), calendar.today.getMonth(), 1)
                }
            }

            Item { Layout.fillWidth: true }

            ShellButton {
                visible: calendar.calendarApp !== ""
                text: qsTr("Calendrier")
                onClicked: {
                    AppLauncher.launch(calendar.calendarApp)
                    calendar.closeRequested()
                }
            }
        }
    }
}
