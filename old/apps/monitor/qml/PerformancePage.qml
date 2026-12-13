import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NashiKit

// Onglet Performances : les ressources à gauche, le détail de celle
// qui est choisie à droite
RowLayout {
    id: page

    required property var monitor

    property string selectedId: "cpu"
    readonly property var resource: monitor.resources.find(r => r.id === selectedId)
        ?? monitor.resources[0] ?? null
    readonly property string span: qsTr("%n seconde(s)", "", Math.round(monitor.historyLength * monitor.interval / 1000))

    // Les identifiants ne changent que si une ressource apparaît ou
    // disparaît : la liste n'est pas recréée à chaque lecture
    property var ids: []

    function syncIds() {
        const next = monitor.resources.map(r => r.id)
        if (next.join("|") !== ids.join("|"))
            ids = next
    }

    spacing: 14

    Connections {
        target: page.monitor
        function onUpdated() { page.syncIds() }
    }

    Component.onCompleted: syncIds()

    ListView {
        Layout.preferredWidth: 244
        Layout.fillHeight: true
        clip: true
        spacing: 3
        boundsBehavior: Flickable.StopAtBounds
        model: page.ids
        ScrollBar.vertical: NScrollBar {}

        delegate: ResourceTile {
            required property string modelData

            width: ListView.view.width - 10
            resource: page.monitor.resources.find(r => r.id === modelData) ?? ({})
            selected: modelData === page.resource?.id
            onClicked: page.selectedId = modelData
        }
    }

    Loader {
        Layout.fillWidth: true
        Layout.fillHeight: true
        active: page.resource !== null
        sourceComponent: ({
            cpu: cpuDetail,
            memory: memoryDetail,
            disk: diskDetail,
            network: networkDetail,
            gpu: gpuDetail
        })[page.resource?.kind]
    }

    Component {
        id: cpuDetail

        CpuDetail { resource: page.resource; span: page.span }
    }

    Component {
        id: memoryDetail

        MemoryDetail { resource: page.resource; span: page.span }
    }

    Component {
        id: diskDetail

        DiskDetail { resource: page.resource; span: page.span }
    }

    Component {
        id: networkDetail

        NetworkDetail { resource: page.resource; span: page.span }
    }

    Component {
        id: gpuDetail

        GpuDetail { resource: page.resource; span: page.span }
    }
}
