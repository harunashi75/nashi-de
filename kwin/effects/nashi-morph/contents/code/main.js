// Nashi Spatial : une surface que le bureau redispose glisse jusqu'à sa
// nouvelle place. Chargé par Nashi seulement quand Spatial est actif.
"use strict";

function morph(window, old) {
    // Pas pendant un déplacement à la main : la fenêtre suit le pointeur.
    // Ni avant qu'une fenêtre neuve se montre (nashi-bridge) : elle est déjà
    // à sa place
    if (!window.normalWindow || window.deleted || !window.visible
            || window.move || window.resize || window.fullScreen || window.opacity === 0)
        return

    const now = window.geometry
    if (old.x === now.x && old.y === now.y && old.width === now.width && old.height === now.height)
        return

    if (window.nashiMorph)
        cancel(window.nashiMorph)

    window.nashiMorph = animate({
        window: window,
        duration: animationTime(280),
        curve: QEasingCurve.OutCubic,
        animations: [{
            type: Effect.Size,
            from: { value1: old.width, value2: old.height },
            to: { value1: now.width, value2: now.height }
        }, {
            type: Effect.Translation,
            from: {
                value1: old.x - now.x - (now.width - old.width) / 2,
                value2: old.y - now.y - (now.height - old.height) / 2
            },
            to: { value1: 0, value2: 0 }
        }]
    })
}

function manage(window) {
    window.windowFrameGeometryChanged.connect(morph)
}

effects.windowAdded.connect(manage)
for (const window of effects.stackingOrder)
    manage(window)
