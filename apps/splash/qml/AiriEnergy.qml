import QtQuick
import NashiKit

// Le souffle d'Airi (energy.frag), un carré centré sur elle
ShaderEffect {
    property real time: 0
    property real turn: 0
    property real mode: 0
    readonly property real pixel: width > 0 ? 2 / width : 0.004
    property color accent: Theme.accentColor
    // Le violet de son corps et le cyan de ses yeux (kit/NAiri.qml)
    property color deep: "#7a40f0"
    property color spark: "#a9e4ff"

    fragmentShader: "qrc:/qt/qml/NashiSplash/energy.frag.qsb"
}
