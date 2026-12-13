#!/usr/bin/env python3
"""Régénère les images de l'écran de démarrage Nashi (rsvg-convert, Ubuntu).

Le même univers que la connexion : les étoiles, Airi au centre, et la
constellation qui se dessine autour d'elle en guise de progression. Les
textes sont en image, donc aucune traduction à embarquer dans l'initramfs ;
le thème anglais (nashi-en) ne remplace que ces images-là.
"""

import math
import subprocess
from pathlib import Path

THEME = Path(__file__).resolve().parent / "nashi"
ENGLISH = THEME.parent / "nashi-en"


def render(name, width, height, body, theme=THEME):
    svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}">'
           f'{body}</svg>')
    subprocess.run(["rsvg-convert", "--format=png", f"--output={theme / name}"],
                   input=svg.encode(), check=True)


def radial(cx, cy, radius, stops):
    steps = "".join(f'<stop offset="{at}" stop-color="{color}" stop-opacity="{alpha}"/>'
                    for at, color, alpha in stops)
    return (f'<radialGradient id="g" gradientUnits="userSpaceOnUse" '
            f'cx="{cx}" cy="{cy}" r="{radius}">{steps}</radialGradient>')


# ── Airi ─────────────────────────────────────────────────
# Le même dessin que kit/NAiri.qml (400 × 390). Plymouth ne sait pas exécuter
# le QML, d'où ces images.
AIRI_WIDTH = 180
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


HEAD = 'rotate(0)'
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
    eyes = "".join(f'<path d="{ellipse(cx, 150, 15, 24)}" fill="#b6f5ff" fill-opacity="0.25"/>'
                   f'<path d="{ellipse(cx, 150, 13, 22)}" fill="#b6f5ff"/>' for cx in (164, 236))
    airi(f"eyes{index}.png", f'<g transform="translate(0 {150 * (1 - lid)}) scale(1 {lid})">{eyes}</g>')

# Son « z » quand elle dort
render("z.png", 16, 16, line("M4 4H12L4 12H12", "#c5b5ff", 2))


def glow(name, size, color, alpha, extra=""):
    half = size / 2
    render(name, size, size,
           radial(half, half, half, [(0, color, alpha), (1, color, 0)])
           + f'<circle cx="{half}" cy="{half}" r="{half}" fill="url(#g)"/>' + extra)


# Le ciel : la nuit et ses nébuleuses ; les étoiles sont posées par le script
def nebula(ident, cx, cy, radius, color, alpha):
    return (radial(cx, cy, radius, [(0, color, alpha), (1, color, 0)]).replace('id="g"', f'id="{ident}"')
            + f'<rect width="640" height="400" fill="url(#{ident})"/>')


render("background.png", 640, 400,
       '<linearGradient id="sky" x1="0" y1="0" x2="0" y2="1">'
       '<stop offset="0" stop-color="#07060c"/><stop offset="1" stop-color="#0e0c18"/></linearGradient>'
       '<rect width="640" height="400" fill="url(#sky)"/>'
       + nebula("a", 140, 288, 243, "#8c74ff", 0.14)
       + nebula("b", 500, 112, 205, "#c774d8", 0.1)
       + nebula("c", 352, 368, 192, "#5c8cff", 0.08))

for index, (size, color) in enumerate(((3, "#ebe8ff"), (4, "#ebe8ff"), (5, "#c5b5ff"))):
    render(f"star{index}.png", size, size,
           f'<circle cx="{size / 2}" cy="{size / 2}" r="{size / 2 - 0.3}" fill="{color}"/>')
glow("star3.png", 12, "#c5b5ff", 0.6, '<circle cx="6" cy="6" r="2" fill="#f3f0ff"/>')

# La première lumière, puis l'éclat du big bang
glow("light.png", 200, "#c5b5ff", 0.9, '<circle cx="100" cy="100" r="6" fill="#ffffff"/>')
glow("flash.png", 400, "#c5b5ff", 0.6)
# La lueur derrière Airi, et celle, rose, du trou noir à l'extinction
glow("core.png", 510, "#8c74ff", 0.16)
glow("hole.png", 420, "#ff7a9c", 0.22)

# La constellation : l'orbite, ses étoiles et les fils de l'une à l'autre.
# RADIUS et NODES sont aussi dans nashi.script.
RADIUS = 170
NODES = 24
for name, alpha, width in (("ring.png", 0.11, 1.2), ("pulse.png", 0.9, 2)):
    render(name, 2 * RADIUS + 4, 2 * RADIUS + 4,
           f'<circle cx="{RADIUS + 2}" cy="{RADIUS + 2}" r="{RADIUS}" fill="none" '
           f'stroke="#c5b5ff" stroke-opacity="{alpha}" stroke-width="{width}"/>')
glow("node.png", 40, "#8c74ff", 0.6, '<circle cx="20" cy="20" r="4.5" fill="#f3f0ff"/>')


def node(index):
    angle = -math.pi / 2 + index * 2 * math.pi / NODES
    return RADIUS * math.cos(angle), RADIUS * math.sin(angle)


for index in range(1, NODES):
    (x0, y0), (x1, y1) = node(index - 1), node(index)
    width, height = math.ceil(abs(x1 - x0)) + 4, math.ceil(abs(y1 - y0)) + 4
    ox, oy = (x0 + x1) / 2 - width / 2, (y0 + y1) / 2 - height / 2
    render(f"seg{index}.png", width, height,
           line(f"M{x0 - ox} {y0 - oy}L{x1 - ox} {y1 - oy}", "#c5b5ff", 1.2, 0.5))

# Marque en haut à gauche : un point et NASHI
render("brand.png", 140, 32,
       radial(16, 16, 14, [(0, "#c5b5ff", 0.6), (1, "#c5b5ff", 0)])
       + '<circle cx="16" cy="16" r="14" fill="url(#g)"/>'
       + '<circle cx="16" cy="16" r="4" fill="#c5b5ff"/>'
       + '<text x="34" y="21" font-family="Ubuntu" font-weight="400" font-size="13" '
         'letter-spacing="4.5" fill="#9c98b3">NASHI</text>')

# Les quelques mots, en français et en anglais
ENGLISH.mkdir(exist_ok=True)
for name, size, color, french, english in (
        ("wake.png", 18, "#b7b2cc", "Nashi se réveille", "Nashi is waking up"),
        ("bye.png", 24, "#f3f0ff", "À tout à l’heure.", "See you soon."),
        ("disk.png", 24, "#f3f0ff", "Le disque est chiffré", "The disk is encrypted")):
    for theme, words in ((THEME, french), (ENGLISH, english)):
        render(name, 480, 40,
               f'<text x="240" y="28" text-anchor="middle" font-family="Ubuntu" font-weight="300" '
               f'font-size="{size}" fill="{color}">{words}</text>', theme)
