import QtQuick
import NashiKit

// Les chiffres d'une ressource, en colonnes qui s'adaptent à la largeur.
// model : [{ label, value, large }]
Flow {
    id: flow

    property var model: []
    property int cellWidth: 180

    spacing: 14
    readonly property int columns: Math.max(1, Math.floor((width + spacing) / (cellWidth + spacing)))

    Repeater {
        model: flow.model.filter(entry => entry.value !== undefined && entry.value !== "")

        Stat {
            required property var modelData

            width: (flow.width - (flow.columns - 1) * flow.spacing) / flow.columns
            label: modelData.label
            value: modelData.value
            large: modelData.large ?? false
        }
    }
}
