import QtQuick

// Dans la barre de titre : passer de la scène Orbite à la vue classique
NButton {
    id: button

    property bool classic: false

    implicitHeight: 30
    text: classic ? "✦ Orbite" : qsTr("Vue classique")
}
