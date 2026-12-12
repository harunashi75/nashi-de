import QtQuick
import QtQuick.Shapes

// L'univers de la connexion et du verrouillage : ciel, nébuleuse et étoiles
// qui s'écartent de la souris. Une image choisie dans les réglages le
// remplace, assombrie pour que le texte reste lisible. Ne lit aucun réglage
// et n'importe que QtQuick.
Rectangle {
    id: night

    property url image: ""
    property bool animated: true
    // Le saut vers le bureau, de 0 à 1
    property real warp: 0
    // Le ciel de jour, celui de la nuit par défaut
    property bool light: false
    // Lumière de nuit : la nébuleuse se réchauffe
    property bool warm: false
    // Éclat des étoiles, baissé en mode calme
    property real starLight: 1

    gradient: Gradient {
        GradientStop { position: 0; color: night.light ? "#ece9f8" : "#07060c" }
        GradientStop { position: 1; color: night.light ? "#dcd6f2" : "#0e0c18" }
    }

    // Les étoiles sont repoussées depuis le centre (mot de passe refusé)
    function burst() {
        for (const s of universe.stars) {
            const dx = s.x + s.ox - width / 2, dy = s.y + s.oy - height / 2
            const d = Math.max(1, Math.hypot(dx, dy))
            if (d < 420) {
                s.vx += dx / d * (1 - d / 420) * 30
                s.vy += dy / d * (1 - d / 420) * 30
            }
        }
    }

    component Cloud: ShapePath {
        id: cloud
        property real px
        property real py
        property real reach
        property color tone
        strokeWidth: -1
        fillGradient: RadialGradient {
            centerX: cloud.px
            centerY: cloud.py
            focalX: centerX
            focalY: centerY
            centerRadius: Math.max(1, cloud.reach)
            GradientStop { position: 0; color: cloud.tone }
            GradientStop { position: 1; color: "#00000000" }
        }
        PathRectangle { width: night.width; height: night.height }
    }

    Item {
        id: universe

        property var stars: []
        property real time: 0
        readonly property int count: Math.max(0, Math.min(420, Math.round(night.width * night.height / 3600)))

        anchors.fill: parent
        visible: !picture.visible

        Shape {
            anchors.fill: parent
            Cloud { px: night.width * 0.22; py: night.height * 0.72; reach: Math.max(night.width, night.height) * 0.38; tone: "#268c74ff" }
            Cloud { px: night.width * 0.78; py: night.height * 0.28; reach: Math.max(night.width, night.height) * 0.32; tone: night.warm ? "#26e8934a" : "#1ac774d8" }
            Cloud { px: night.width * 0.55; py: night.height * 0.92; reach: Math.max(night.width, night.height) * 0.3; tone: "#175c8cff" }
        }

        Repeater {
            id: dots

            model: universe.count

            delegate: Rectangle {
                antialiasing: true
                radius: height / 2
            }
            onItemAdded: place.restart()
        }

        HoverHandler { id: mouse }

        function scatter() {
            const list = []
            for (let i = 0; i < dots.count; ++i) {
                const z = Math.pow(Math.random(), 2)
                list.push({ x: Math.random() * night.width, y: Math.random() * night.height, z: z,
                            r: 0.5 + z * 1.4, p: Math.random() * 7, ox: 0, oy: 0, vx: 0, vy: 0 })
                const dot = dots.itemAt(i)
                if (dot)
                    dot.color = Math.random() < 0.22 ? (night.light ? "#6a53d4" : "#c5b5ff")
                                                     : (night.light ? "#8c80c0" : "#ebe8ff")
            }
            stars = list
            draw()
        }

        function step() {
            time += 0.033
            for (const s of stars) {
                if (mouse.hovered && night.warp === 0) {
                    const dx = s.x + s.ox - mouse.point.position.x, dy = s.y + s.oy - mouse.point.position.y
                    const d = Math.max(1, Math.hypot(dx, dy))
                    if (d < 150) {
                        const force = Math.pow(1 - d / 150, 2) * (2.4 + s.z * 4.8)
                        s.vx += dx / d * force
                        s.vy += dy / d * force
                    }
                }
                // Un ressort la ramène à sa place
                s.vx = (s.vx - s.ox * 0.024) * 0.77
                s.vy = (s.vy - s.oy * 0.024) * 0.77
                s.ox += s.vx
                s.oy += s.vy
            }
            draw()
        }

        function draw() {
            const w = Math.max(1, night.width), cx = w / 2, cy = night.height / 2
            const warp = night.warp
            for (let i = 0; i < stars.length; ++i) {
                const s = stars[i], dot = dots.itemAt(i)
                if (!dot)
                    continue
                let x = (s.x + time * (1 + s.z * 5)) % w + s.ox, y = s.y + s.oy
                const size = s.r * 2
                let length = size, angle = 0
                if (warp > 0) {
                    // Chaque étoile devient un trait qui fuit le centre
                    const push = 1 + warp * warp * (2 + s.z * 3)
                    const dx = x - cx, dy = y - cy
                    length = size + Math.hypot(dx, dy) * push * warp * 0.35
                    x = cx + dx * push * (1 - warp * 0.17)
                    y = cy + dy * push * (1 - warp * 0.17)
                    angle = Math.atan2(dy, dx) * 180 / Math.PI
                }
                dot.width = length
                dot.height = size
                dot.rotation = angle
                dot.x = x - length / 2
                dot.y = y - size / 2
                dot.opacity = night.starLight * (0.3 + s.z * 0.7) * (0.75 + 0.25 * Math.sin(time * 1.6 + s.p))
            }
        }

        Timer { id: place; interval: 0; onTriggered: universe.scatter() }
        Timer {
            interval: 33
            repeat: true
            running: night.animated && universe.visible
            onTriggered: universe.step()
        }
    }

    onWidthChanged: place.restart()
    onHeightChanged: place.restart()
    onWarpChanged: universe.draw()
    onLightChanged: place.restart()

    Image {
        id: picture
        anchors.fill: parent
        source: night.image
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        visible: status === Image.Ready
    }
    Rectangle {
        anchors.fill: parent
        visible: picture.visible
        color: "#8c08070d"
    }
}
