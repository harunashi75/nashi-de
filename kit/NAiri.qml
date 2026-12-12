import QtQuick
import QtQuick.Shapes

// Airi, le petit robot de la maquette Nashi Vision 4, redessiné en QML (mêmes
// formes, mêmes couleurs). Il ne dépend que de QtQuick : le greeter et
// l'écran de verrouillage l'utilisent aussi.
//
// mood : "idle", "listening" (écoute), "thinking" (réfléchit), "happy",
// "sleep" ou "error".
Item {
    id: robot

    property string mood: "idle"
    // Faux : le robot reste immobile (mouvement réduit, contraste élevé)
    property bool animated: true
    // Regard, de -1 à 1 (suivre le pointeur)
    property real lookX: 0
    property real lookY: 0
    // Elle écoute la musique avec toi
    property bool dancing: false
    // Un câlin (appui long) : un cœur
    property bool loved: false
    // Un tour demandé (« /danse ») : "dance", "party", "spin", "jump",
    // "wave", "love", "sleep", "hide", ou rien
    property string trick: ""
    // Les yeux fermés par politesse (un mot de passe qu'on tape)
    property bool shy: false

    implicitWidth: 200
    implicitHeight: 195
    height: width * 390 / 400

    // Pendant un tour, il remplace l'humeur
    readonly property string shownMood: trick === "sleep" ? "sleep" : trick !== "" ? "happy" : mood
    readonly property bool dancingHard: trick === "dance" || trick === "party"

    readonly property bool listening: shownMood === "listening"
    readonly property bool thinking: shownMood === "thinking"
    readonly property bool happy: shownMood === "happy"
    readonly property bool asleep: shownMood === "sleep"
    readonly property bool failed: shownMood === "error"
    readonly property bool moving: animated && visible

    // Élévation du robot (flotte, ou rebondit quand il est content)
    property real lift: 0
    property real wave: -65
    property real shake: 0
    property real blink: 1
    property real spin: 0
    property real pulse: 1

    SequentialAnimation {
        running: robot.moving && !robot.happy && robot.trick === ""
        loops: Animation.Infinite
        NumberAnimation { target: robot; property: "lift"; to: -12; duration: robot.asleep ? 3000 : 1700; easing.type: Easing.InOutSine }
        NumberAnimation { target: robot; property: "lift"; to: 0; duration: robot.asleep ? 3000 : 1700; easing.type: Easing.InOutSine }
    }
    SequentialAnimation {
        running: robot.moving && robot.happy && robot.trick !== "jump" && !robot.dancingHard
        loops: Animation.Infinite
        NumberAnimation { target: robot; property: "lift"; to: -22; duration: 800; easing.type: Easing.InOutQuad }
        NumberAnimation { target: robot; property: "lift"; to: 0; duration: 800; easing.type: Easing.InOutQuad }
    }
    SequentialAnimation on wave {
        running: robot.moving && robot.happy
        loops: Animation.Infinite
        NumberAnimation { to: -105; duration: 650; easing.type: Easing.InOutSine }
        NumberAnimation { to: -65; duration: 650; easing.type: Easing.InOutSine }
    }
    SequentialAnimation on shake {
        running: robot.moving && robot.failed
        loops: 3
        NumberAnimation { to: -8; duration: 90 }
        NumberAnimation { to: 8; duration: 175 }
        NumberAnimation { to: 0; duration: 90 }
    }
    SequentialAnimation on blink {
        running: robot.moving
        loops: Animation.Infinite
        PauseAnimation { duration: 2300 }
        NumberAnimation { to: 0.08; duration: 90 }
        NumberAnimation { to: 1; duration: 110 }
        PauseAnimation { duration: 2500 }
    }
    NumberAnimation on spin {
        running: robot.moving && robot.thinking
        from: 0
        to: 360
        duration: 3000
        loops: Animation.Infinite
    }
    SequentialAnimation on pulse {
        running: robot.moving && robot.listening
        loops: Animation.Infinite
        NumberAnimation { to: 0.35; duration: 500 }
        NumberAnimation { to: 1; duration: 500 }
    }
    // Les tours. « groove » va de -1 à 1 au rythme de la danse, « turn » est
    // la pirouette, « drop » la plongée hors champ de cache-cache
    property real groove: 0
    property real turn: 0
    property real drop: 0
    property real leap: 0

    SequentialAnimation on groove {
        running: robot.moving && robot.dancingHard
        loops: Animation.Infinite
        NumberAnimation { to: 1; duration: 260; easing.type: Easing.InOutSine }
        NumberAnimation { to: -1; duration: 260; easing.type: Easing.InOutSine }
    }
    SequentialAnimation {
        running: robot.moving && robot.dancingHard
        loops: Animation.Infinite
        NumberAnimation { target: robot; property: "leap"; to: -30; duration: 130; easing.type: Easing.OutQuad }
        NumberAnimation { target: robot; property: "leap"; to: 0; duration: 130; easing.type: Easing.InQuad }
    }
    SequentialAnimation {
        running: robot.moving && robot.trick === "jump"
        loops: Animation.Infinite
        NumberAnimation { target: robot; property: "leap"; to: -95; duration: 330; easing.type: Easing.OutQuad }
        NumberAnimation { target: robot; property: "leap"; to: 0; duration: 330; easing.type: Easing.InQuad }
        PauseAnimation { duration: 90 }
    }
    NumberAnimation on turn {
        running: robot.moving && robot.trick === "spin"
        from: 0
        to: 360
        duration: 700
        loops: Animation.Infinite
    }
    SequentialAnimation on drop {
        running: robot.moving && robot.trick === "hide"
        NumberAnimation { to: 420; duration: 450; easing.type: Easing.InBack }
        PauseAnimation { duration: 1300 }
        NumberAnimation { to: 0; duration: 500; easing.type: Easing.OutBack }
    }
    onTrickChanged: {
        groove = 0
        turn = 0
        drop = 0
        leap = 0
        lift = 0
    }

    // Le balancement de la tête en musique
    property real sway: 0
    readonly property bool swaying: dancing && (mood === "idle" || mood === "happy")
    SequentialAnimation on sway {
        running: robot.moving && robot.swaying
        loops: Animation.Infinite
        NumberAnimation { to: 7; duration: 520; easing.type: Easing.InOutSine }
        NumberAnimation { to: -7; duration: 520; easing.type: Easing.InOutSine }
    }
    onSwayingChanged: if (!swaying) sway = 0
    onFailedChanged: if (!failed) shake = 0
    onListeningChanged: if (!listening) pulse = 1
    onHappyChanged: if (!happy) wave = -65

    // Coordonnées de la maquette (400 × 390), mises à l'échelle du composant
    Item {
        id: stage

        width: 400
        height: 390
        scale: robot.width / 400
        transformOrigin: Item.TopLeft
        opacity: robot.asleep ? 0.8 : 1

        // Contour d'une ellipse ou d'un rectangle arrondi, en SVG
        function ellipse(cx, cy, rx, ry) {
            return "M" + (cx - rx) + " " + cy + "A" + rx + " " + ry + " 0 1 1 " + (cx + rx) + " " + cy
                + "A" + rx + " " + ry + " 0 1 1 " + (cx - rx) + " " + cy + "Z"
        }
        function rounded(x, y, w, h, r) {
            return "M" + (x + r) + " " + y + "H" + (x + w - r) + "A" + r + " " + r + " 0 0 1 " + (x + w) + " " + (y + r)
                + "V" + (y + h - r) + "A" + r + " " + r + " 0 0 1 " + (x + w - r) + " " + (y + h)
                + "H" + (x + r) + "A" + r + " " + r + " 0 0 1 " + x + " " + (y + h - r)
                + "V" + (y + r) + "A" + r + " " + r + " 0 0 1 " + (x + r) + " " + y + "Z"
        }

        // Dégradés de la maquette
        component ShellPart: Shape {
            id: part
            preferredRendererType: Shape.CurveRenderer
            property string d
            property rect box
            property color line: "transparent"
            property real lineWidth: 0
            width: 400; height: 390
            ShapePath {
                strokeColor: part.line
                strokeWidth: part.lineWidth > 0 ? part.lineWidth : -1
                fillGradient: LinearGradient {
                    x1: box.x; y1: box.y
                    x2: box.x + 0.8 * box.width; y2: box.y + box.height
                    GradientStop { position: 0; color: "#ffffff" }
                    GradientStop { position: 0.55; color: "#e7e1f5" }
                    GradientStop { position: 1; color: "#9284b5" }
                }
                PathSvg { path: d }
            }
        }
        component PurplePart: Shape {
            id: part
            preferredRendererType: Shape.CurveRenderer
            property string d
            property rect box
            property color line: "transparent"
            property real lineWidth: 0
            width: 400; height: 390
            ShapePath {
                strokeColor: part.line
                strokeWidth: part.lineWidth > 0 ? part.lineWidth : -1
                fillGradient: LinearGradient {
                    x1: box.x; y1: box.y
                    x2: box.x + 0.7 * box.width; y2: box.y + box.height
                    GradientStop { position: 0; color: "#b49ae8" }
                    GradientStop { position: 0.5; color: "#7951b3" }
                    GradientStop { position: 1; color: "#432a72" }
                }
                PathSvg { path: d }
            }
        }
        component FacePart: Shape {
            id: part
            preferredRendererType: Shape.CurveRenderer
            property string d
            property rect box
            property color line: "transparent"
            property real lineWidth: 0
            width: 400; height: 390
            ShapePath {
                strokeColor: part.line
                strokeWidth: part.lineWidth > 0 ? part.lineWidth : -1
                fillGradient: RadialGradient {
                    centerX: box.x + 0.4 * box.width
                    centerY: box.y + 0.25 * box.height
                    focalX: centerX
                    focalY: centerY
                    centerRadius: 0.85 * box.width
                    GradientStop { position: 0; color: "#332b50" }
                    GradientStop { position: 1; color: "#100e20" }
                }
                PathSvg { path: d }
            }
        }
        // Trait ou aplat uni
        component FlatPart: Shape {
            id: part
            preferredRendererType: Shape.CurveRenderer
            property string d
            property color fill: "transparent"
            property color line: "transparent"
            property real lineWidth: 0
            property int cap: ShapePath.RoundCap
            width: 400; height: 390
            ShapePath {
                fillColor: part.fill
                strokeColor: part.line
                strokeWidth: part.lineWidth > 0 ? part.lineWidth : -1
                capStyle: part.cap
                joinStyle: ShapePath.RoundJoin
                PathSvg { path: d }
            }
        }

        // Ombre au sol : un disque aplati
        Item {
            x: 200; y: 350
            transform: Scale { yScale: 17 / 105 }
            Shape {
                preferredRendererType: Shape.CurveRenderer
                ShapePath {
                    strokeWidth: -1
                    fillGradient: RadialGradient {
                        centerX: 0; centerY: 0; focalX: 0; focalY: 0
                        centerRadius: 105
                        GradientStop { position: 0; color: "#a6080610" }
                        GradientStop { position: 1; color: "#00080610" }
                    }
                    PathSvg { path: stage.ellipse(0, 0, 105, 105) }
                }
            }
        }

        // Anneau en pointillés quand il écoute ou réfléchit
        Item {
            width: 400; height: 390
            opacity: robot.listening || robot.thinking ? 1 : 0
            visible: opacity > 0
            Behavior on opacity { enabled: robot.animated; NumberAnimation { duration: 400 } }
            transform: Rotation { origin.x: 200; origin.y: 192; angle: robot.spin }
            Shape {
                preferredRendererType: Shape.CurveRenderer
                width: 400; height: 390
                ShapePath {
                    fillColor: "transparent"
                    strokeColor: "#b59af5"
                    strokeWidth: 2
                    strokeStyle: ShapePath.DashLine
                    dashPattern: [5, 8]
                    PathSvg { path: stage.ellipse(200, 192, 155, 155) }
                }
            }
        }

        // Tout le robot, qui flotte
        Item {
            id: bot

            width: 400; height: 390
            x: robot.groove * 16
            y: robot.lift + robot.leap + robot.drop
            opacity: robot.drop > 300 ? 0 : 1
            transform: [
                Rotation {
                    origin.x: 200; origin.y: 220
                    angle: robot.dancingHard ? robot.groove * 11 : robot.happy ? -robot.lift / 22 * 3 : 0
                },
                Rotation {
                    origin.x: 200; origin.y: 220
                    axis { x: 0; y: 1; z: 0 }
                    angle: robot.turn
                }
            ]

            // Bras gauche : il se lève en dansant
            Item {
                width: 400; height: 390
                transform: Rotation {
                    origin.x: 140; origin.y: 255
                    angle: robot.dancingHard ? 85 + robot.groove * 30 : 0
                }
                PurplePart {
                    d: "M145 240 Q110 240 109 280 Q110 300 130 296 L155 264Z"
                    box: Qt.rect(109, 240, 46, 60)
                }
                ShellPart { d: stage.ellipse(121, 291, 17, 14); box: Qt.rect(104, 277, 34, 28) }
            }

            // Bras droit : il salue quand Airi est contente
            Item {
                width: 400; height: 390
                transform: Rotation {
                    origin.x: 260; origin.y: 255
                    angle: robot.dancingHard ? -85 + robot.groove * 30 : robot.happy ? robot.wave : 0
                }
                PurplePart {
                    d: "M255 240 Q290 240 291 280 Q290 300 270 296 L245 264Z"
                    box: Qt.rect(245, 240, 46, 60)
                }
                ShellPart { d: stage.ellipse(279, 291, 17, 14); box: Qt.rect(262, 277, 34, 28) }
            }

            // Pieds
            ShellPart { d: stage.ellipse(177, 318, 26, 23); box: Qt.rect(151, 295, 52, 46) }
            ShellPart { d: stage.ellipse(224, 318, 26, 23); box: Qt.rect(198, 295, 52, 46) }

            // Corps, col et « N »
            PurplePart {
                d: "M150 225 Q200 209 250 225 Q270 260 260 301 Q200 323 140 301 Q130 260 150 225Z"
                box: Qt.rect(130, 212, 140, 105)
                line: "#ac8ee1"; lineWidth: 2
            }
            FlatPart { d: "M151 234 Q200 258 249 234"; line: "#4c307d"; lineWidth: 14 }
            FlatPart { d: "M184 292 V263 L215 292 V263"; line: "#ffffff"; lineWidth: 9 }

            // Tête
            Item {
                id: head

                width: 400; height: 390
                transform: Rotation {
                    origin.x: 200; origin.y: 170
                    angle: (robot.thinking ? -12 : robot.listening ? 8 : 0) + robot.shake + robot.sway
                    Behavior on angle { enabled: robot.animated; NumberAnimation { duration: 500; easing.type: Easing.OutCubic } }
                }

                // Oreilles du haut
                ShellPart {
                    d: "M139 89 Q85 73 83 23 Q141 17 170 74Z"
                    box: Qt.rect(83, 17, 87, 72)
                    line: "#c4b3e0"; lineWidth: 2
                }
                PurplePart { d: "M140 74 Q108 62 99 37 Q137 38 153 65Z"; box: Qt.rect(99, 37, 54, 37) }
                ShellPart {
                    d: "M261 89 Q315 73 317 23 Q259 17 230 74Z"
                    box: Qt.rect(230, 17, 87, 72)
                    line: "#c4b3e0"; lineWidth: 2
                }
                PurplePart { d: "M260 74 Q292 62 301 37 Q263 38 247 65Z"; box: Qt.rect(247, 37, 54, 37) }

                ShellPart {
                    d: stage.rounded(82, 72, 236, 163, 77)
                    box: Qt.rect(82, 72, 236, 163)
                    line: "#f4edff"; lineWidth: 2
                }
                FacePart {
                    d: stage.rounded(100, 87, 200, 131, 60)
                    box: Qt.rect(100, 87, 200, 131)
                    line: "#655582"; lineWidth: 3
                }
                FlatPart { d: "M122 116 Q200 79 278 116"; line: "#12ffffff"; lineWidth: 8 }

                // Écouteurs
                PurplePart {
                    d: stage.rounded(69, 119, 34, 69, 17)
                    box: Qt.rect(69, 119, 34, 69)
                    line: "#d8c7fa"; lineWidth: 2
                }
                PurplePart {
                    d: stage.rounded(297, 119, 34, 69, 17)
                    box: Qt.rect(297, 119, 34, 69)
                    line: "#d8c7fa"; lineWidth: 2
                }
                Item {
                    width: 400; height: 390
                    opacity: robot.pulse
                    // Lueur puis trait
                    FlatPart { d: stage.ellipse(85, 153, 9, 23); line: "#40a9edff"; lineWidth: 8 }
                    FlatPart { d: stage.ellipse(315, 153, 9, 23); line: "#40a9edff"; lineWidth: 8 }
                    FlatPart { d: stage.ellipse(85, 153, 9, 23); line: "#a9edff"; lineWidth: 3 }
                    FlatPart { d: stage.ellipse(315, 153, 9, 23); line: "#a9edff"; lineWidth: 3 }
                }

                // Yeux : ils suivent le regard, ou se tournent quand elle réfléchit
                Item {
                    id: eyes

                    width: 400; height: 390
                    x: robot.thinking ? 12 : robot.lookX * 9
                    y: robot.thinking ? -7 : robot.lookY * 6
                    Behavior on x { enabled: robot.animated; NumberAnimation { duration: 150 } }
                    Behavior on y { enabled: robot.animated; NumberAnimation { duration: 150 } }

                    // Ouverts
                    Item {
                        width: 400; height: 390
                        visible: !robot.happy && !robot.asleep && !robot.failed && !robot.shy
                        transform: Scale { origin.x: 200; origin.y: 139; yScale: robot.blink }
                        FlatPart { d: stage.ellipse(164, 139, 15, 24); fill: "#40b6f5ff" }
                        FlatPart { d: stage.ellipse(236, 139, 15, 24); fill: "#40b6f5ff" }
                        FlatPart { d: stage.ellipse(164, 139, 13, 22); fill: "#b6f5ff" }
                        FlatPart { d: stage.ellipse(236, 139, 13, 22); fill: "#b6f5ff" }
                    }
                    // Content : deux arcs vers le haut
                    Item {
                        width: 400; height: 390
                        visible: robot.happy && !robot.shy
                        FlatPart { d: "M148 146 Q164 120 180 146 M220 146 Q236 120 252 146"; line: "#b6f5ff"; lineWidth: 7 }
                    }
                    // Endormie : paupières fermées
                    Item {
                        width: 400; height: 390
                        visible: robot.asleep || robot.shy
                        FlatPart { d: "M148 143 Q164 155 180 143 M220 143 Q236 155 252 143"; line: "#b6f5ff"; lineWidth: 5 }
                    }
                    // Erreur : deux croix
                    Item {
                        width: 400; height: 390
                        visible: robot.failed
                        FlatPart {
                            d: "M151 128 L177 153 M177 128 L151 153 M223 128 L249 153 M249 128 L223 153"
                            line: "#b6f5ff"; lineWidth: 5
                        }
                    }
                }

                FlatPart { d: "M190 180 Q200 188 210 180"; line: "#ccb6f5ff"; lineWidth: 3 }
            }

            Text {
                x: 318; y: 66 - robot.sway * 2
                visible: robot.swaying || robot.dancingHard
                text: "♪"
                color: "#c6a8ff"
                font { family: "Ubuntu"; pixelSize: 44 }
            }
            Text {
                x: 44; y: 40
                visible: robot.loved || robot.trick === "love"
                text: "♥"
                color: "#ff8fb8"
                font { family: "Ubuntu"; pixelSize: 62 }
            }

            Text {
                x: 310; y: 52
                visible: robot.asleep
                text: "z Z"
                color: "#c6a8ff"
                font { family: "Ubuntu"; pixelSize: 24 }
            }
        }
    }

    // Le regard suit le pointeur quand il passe sur le robot
    HoverHandler {
        id: hover

        enabled: robot.animated
        onPointChanged: {
            if (!hovered)
                return
            robot.lookX = Math.max(-1, Math.min(1, (point.position.x - robot.width / 2) / (robot.width / 2)))
            robot.lookY = Math.max(-1, Math.min(1, (point.position.y - robot.height / 2) / (robot.height / 2)))
        }
        onHoveredChanged: if (!hovered) { robot.lookX = 0; robot.lookY = 0 }
    }
}
