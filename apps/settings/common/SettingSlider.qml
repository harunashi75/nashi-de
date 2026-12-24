import QtQuick
import QtQuick.Controls
import NashiKit

NSlider {
    id: slider

    required property real savedValue
    signal committed(real value)

    property string valueText: ""

    rightPadding: valueText === "" ? 6 : 52

    Text {
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        text: slider.valueText
        color: Theme.textColor
        font.pixelSize: Theme.scaled(13)
    }

    live: false
    snapMode: Slider.SnapAlways

    function syncValue() {
        value = Math.min(to, Math.max(from, savedValue))
    }

    function commit() {
        const next = value
        syncValue()
        if (next !== value)
            committed(next)
    }

    Component.onCompleted: syncValue()
    onSavedValueChanged: syncValue()
    onPressedChanged: {
        if (!pressed)
            commit()
    }
    onMoved: {
        if (!pressed)
            commit()
    }
}
