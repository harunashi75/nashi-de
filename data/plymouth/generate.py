#!/usr/bin/env python3
"""Régénère les images de l'écran de démarrage Nashi (rsvg-convert, Ubuntu).

Style de Nashi Vision : la nuit, Airi qui réfléchit au centre de son souffle,
la marque et son point en haut à gauche, et la barre « Demande » qui sert de
progression.

L'anneau (energy*.png) et l'étincelle (flare.png) sont la scène même de
l'écran de chargement (apps/splash), à exporter avec une carte graphique :
    nashi-splash --render-boot data/plymouth/nashi
"""

import math
import subprocess
from pathlib import Path

THEME = Path(__file__).resolve().parent / "nashi"


def render(name, width, height, body):
    svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}">'
           f'{body}</svg>')
    subprocess.run(["rsvg-convert", "--format=png", f"--output={THEME / name}"],
                   input=svg.encode(), check=True)


def radial(cx, cy, radius, stops):
    steps = "".join(f'<stop offset="{at}" stop-color="{color}" stop-opacity="{alpha}"/>'
                    for at, color, alpha in stops)
    return (f'<radialGradient id="g" gradientUnits="userSpaceOnUse" '
            f'cx="{cx}" cy="{cy}" r="{radius}">{steps}</radialGradient>')


# ── Airi ─────────────────────────────────────────────────
# Le même dessin que kit/NAiri.qml (400 × 390), dans sa pose de réflexion :
# tête penchée, yeux levés, anneau en pointillés. Plymouth ne sait pas
# exécuter le QML, d'où ces images.
AIRI_WIDTH = 220
AIRI_HEIGHT = round(AIRI_WIDTH * 390 / 400)


def airi(name, body):
    """Une image au format du robot, dessinée dans ses coordonnées"""
    render(name, AIRI_WIDTH, AIRI_HEIGHT,
           f'<g transform="scale({AIRI_WIDTH / 400})">{body}</g>')


def stroke(color, width, opacity=1):
    return (f'stroke="{color}" stroke-width="{width}" stroke-opacity="{opacity}" '
            'stroke-linecap="round" stroke-linejoin="round"')


class Robot:
    """Formes et dégradés du robot ; chaque dégradé a son identifiant"""

    def __init__(self):
        self.count = 0

    def gradient(self, d, box, stops, reach, line, width):
        self.count += 1
        x, y, w, h = box
        steps = "".join(f'<stop offset="{at}" stop-color="{color}"/>' for at, color in stops)
        outline = stroke(line, width) if line else ""
        return (f'<linearGradient id="p{self.count}" gradientUnits="userSpaceOnUse" '
                f'x1="{x}" y1="{y}" x2="{x + reach * w}" y2="{y + h}">{steps}</linearGradient>'
                f'<path d="{d}" fill="url(#p{self.count})" {outline}/>')

    def shell(self, d, box, line=None, width=0):
        return self.gradient(d, box, [(0, "#ffffff"), (0.55, "#e7e1f5"), (1, "#9284b5")], 0.8, line, width)

    def purple(self, d, box, line=None, width=0):
        return self.gradient(d, box, [(0, "#b49ae8"), (0.5, "#7951b3"), (1, "#432a72")], 0.7, line, width)

    def face(self, d, box, line, width):
        self.count += 1
        x, y, w, h = box
        return (f'<radialGradient id="p{self.count}" gradientUnits="userSpaceOnUse" '
                f'cx="{x + 0.4 * w}" cy="{y + 0.25 * h}" r="{0.85 * w}">'
                '<stop offset="0" stop-color="#332b50"/><stop offset="1" stop-color="#100e20"/>'
                f'</radialGradient><path d="{d}" fill="url(#p{self.count})" {stroke(line, width)}/>')


def ellipse(cx, cy, rx, ry):
    return (f"M{cx - rx} {cy}A{rx} {ry} 0 1 1 {cx + rx} {cy}"
            f"A{rx} {ry} 0 1 1 {cx - rx} {cy}Z")


def rounded(x, y, w, h, r):
    return (f"M{x + r} {y}H{x + w - r}A{r} {r} 0 0 1 {x + w} {y + r}V{y + h - r}"
            f"A{r} {r} 0 0 1 {x + w - r} {y + h}H{x + r}A{r} {r} 0 0 1 {x} {y + h - r}"
            f"V{y + r}A{r} {r} 0 0 1 {x + r} {y}Z")


def line(d, color, width, opacity=1):
    return f'<path d="{d}" fill="none" {stroke(color, width, opacity)}/>'


HEAD = 'rotate(-12 200 170)'
robot = Robot()
body = [
    # Bras
    robot.purple("M145 240 Q110 240 109 280 Q110 300 130 296 L155 264Z", (109, 240, 46, 60)),
    robot.shell(ellipse(121, 291, 17, 14), (104, 277, 34, 28)),
    robot.purple("M255 240 Q290 240 291 280 Q290 300 270 296 L245 264Z", (245, 240, 46, 60)),
    robot.shell(ellipse(279, 291, 17, 14), (262, 277, 34, 28)),
    # Pieds, corps, col et « N »
    robot.shell(ellipse(177, 318, 26, 23), (151, 295, 52, 46)),
    robot.shell(ellipse(224, 318, 26, 23), (198, 295, 52, 46)),
    robot.purple("M150 225 Q200 209 250 225 Q270 260 260 301 Q200 323 140 301 Q130 260 150 225Z",
                 (130, 212, 140, 105), "#ac8ee1", 2),
    line("M151 234 Q200 258 249 234", "#4c307d", 14),
    line("M184 292 V263 L215 292 V263", "#ffffff", 9),
    f'<g transform="{HEAD}">',
    # Oreilles
    robot.shell("M139 89 Q85 73 83 23 Q141 17 170 74Z", (83, 17, 87, 72), "#c4b3e0", 2),
    robot.purple("M140 74 Q108 62 99 37 Q137 38 153 65Z", (99, 37, 54, 37)),
    robot.shell("M261 89 Q315 73 317 23 Q259 17 230 74Z", (230, 17, 87, 72), "#c4b3e0", 2),
    robot.purple("M260 74 Q292 62 301 37 Q263 38 247 65Z", (247, 37, 54, 37)),
    # Tête et visage
    robot.shell(rounded(82, 72, 236, 163, 77), (82, 72, 236, 163), "#f4edff", 2),
    robot.face(rounded(100, 87, 200, 131, 60), (100, 87, 200, 131), "#655582", 3),
    line("M122 116 Q200 79 278 116", "#ffffff", 8, 0.07),
    # Écouteurs
    robot.purple(rounded(69, 119, 34, 69, 17), (69, 119, 34, 69), "#d8c7fa", 2),
    robot.purple(rounded(297, 119, 34, 69, 17), (297, 119, 34, 69), "#d8c7fa", 2),
    line(ellipse(85, 153, 9, 23), "#a9edff", 8, 0.25),
    line(ellipse(315, 153, 9, 23), "#a9edff", 8, 0.25),
    line(ellipse(85, 153, 9, 23), "#a9edff", 3),
    line(ellipse(315, 153, 9, 23), "#a9edff", 3),
    # Bouche
    line("M190 180 Q200 188 210 180", "#b6f5ff", 3, 0.8),
    "</g>",
]
airi("airi.png", "".join(body))

# Les yeux à part, pour qu'ils clignent : ouverts, mi-clos, fermés
for index, lid in enumerate((1, 0.45, 0.08)):
    eyes = "".join(f'<path d="{ellipse(cx, 139, 15, 24)}" fill="#b6f5ff" fill-opacity="0.25"/>'
                   f'<path d="{ellipse(cx, 139, 13, 22)}" fill="#b6f5ff"/>' for cx in (164, 236))
    airi(f"eyes{index}.png",
         f'<g transform="{HEAD} translate(12 -7) translate(0 {139 * (1 - lid)}) scale(1 {lid})">{eyes}</g>')

# L'ombre au sol, qui ne flotte pas avec elle
airi("shadow.png",
     radial(0, 0, 105, [(0, "#000000", 0.6), (1, "#000000", 0)])
     + '<g transform="translate(200 350) scale(1 0.162)"><circle r="105" fill="url(#g)"/></g>')

# L'anneau en pointillés qui tourne pendant qu'elle réfléchit : 36 traits,
# donc 10° suffisent pour un tour sans couture, en DASH_FRAMES images
DASH_FRAMES = 16
DASH_SIZE = 200
for index in range(DASH_FRAMES):
    radius = 92
    period = 2 * math.pi * radius / 36
    render(f"dash{index}.png", DASH_SIZE, DASH_SIZE,
           f'<circle cx="100" cy="100" r="{radius}" fill="none" stroke="#b59af5" stroke-width="1.4" '
           f'stroke-dasharray="{period * 0.4} {period * 0.6}" '
           f'transform="rotate({index * 10 / DASH_FRAMES} 100 100)"/>')

# La nuit bleue derrière l'anneau
render("background.png", 640, 400,
       '<rect width="640" height="400" fill="#06070f"/>'
       + radial(320, 172, 320, [(0, "#0f1236", 1), (1, "#06070f", 1)])
       + '<rect width="640" height="400" fill="url(#g)"/>')

# La lueur violette à l'intérieur de l'anneau
render("core.png", 360, 360,
       radial(180, 180, 180, [(0, "#7a40f0", 0.3), (0.7, "#5a1fc4", 0.26), (1, "#3a1590", 0)])
       + '<circle cx="180" cy="180" r="180" fill="url(#g)"/>')

# Marque en haut à gauche : le point de la barre « Demande » et NASHI
render("brand.png", 140, 32,
       radial(16, 16, 14, [(0, "#c5b5ff", 0.6), (1, "#c5b5ff", 0)])
       + '<circle cx="16" cy="16" r="14" fill="url(#g)"/>'
       + '<circle cx="16" cy="16" r="4" fill="#c5b5ff"/>'
       + '<text x="34" y="21" font-family="Ubuntu" font-weight="400" font-size="13" '
         'letter-spacing="4.5" fill="#9c98b3">NASHI</text>')

# La barre : la pastille, son point lumineux, la piste et son remplissage
render("bar.png", 380, 56,
       '<rect x="0.5" y="0.5" width="379" height="55" rx="27.5" fill="#14121e" '
       'fill-opacity="0.85" stroke="#2a2638"/>')
render("glow.png", 32, 32,
       radial(16, 16, 16, [(0, "#c5b5ff", 0.75), (1, "#c5b5ff", 0)])
       + '<circle cx="16" cy="16" r="16" fill="url(#g)"/>'
       + '<circle cx="16" cy="16" r="4" fill="#c5b5ff"/>')
for name, color in (("track.png", "#2a2638"), ("fill.png", "#c5b5ff")):
    render(name, 16, 4, f'<rect width="16" height="4" fill="{color}"/>')

render("bullet.png", 14, 14, '<circle cx="7" cy="7" r="5" fill="#f3f0ff"/>')
