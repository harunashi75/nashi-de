#!/usr/bin/env python3
"""Régénère les images de l'écran de démarrage Nashi, en Calme (rsvg-convert, Ubuntu).

Le même dessin qu'Airi dans kit/NAiriLight.qml : un halo, une petite lumière
et deux yeux, avec un anneau fin qui se ferme pendant le chargement.
Maquette : design/calme/ecrans.html. Plymouth ne sait pas exécuter le QML,
d'où ces images. Les textes sont en image, donc aucune traduction à embarquer
dans l'initramfs ; le thème anglais (nashi-en) ne remplace que ces images-là.
"""

import math
import subprocess
from pathlib import Path

THEME = Path(__file__).resolve().parent / "nashi"
ENGLISH = THEME.parent / "nashi-en"

BG = "#0c0c0d"
INK = "#ecebe8"
SOFT = "#8d8b86"
FAINT = "#4a4946"
LINE = "#2a2a2b"
LIGHT = "#b7a8ff"

# Taille d'Airi au démarrage (la maquette : 76 px)
SIZE = 76
# Le halo déborde de 60 % de chaque côté
GLOW = round(SIZE * 2.2)
# L'anneau : 14 px autour d'Airi
RING = SIZE + 28
SEGMENTS = 48


def render(name, width, height, body, theme=THEME):
    svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}">'
           f'{body}</svg>')
    subprocess.run(["rsvg-convert", "--format=png", f"--output={theme / name}"],
                   input=svg.encode(), check=True)


def mix(a, b, t):
    """a mélangé à b, t de a"""
    ca = [int(a[i:i + 2], 16) for i in (1, 3, 5)]
    cb = [int(b[i:i + 2], 16) for i in (1, 3, 5)]
    return "#" + "".join(f"{round(x * t + y * (1 - t)):02x}" for x, y in zip(ca, cb))


# ── Airi ─────────────────────────────────────────────────
# Le halo (sa respiration se fait par l'opacité dans le script)
render("glow.png", GLOW, GLOW,
       f'<radialGradient id="g" cx="50%" cy="50%" r="50%">'
       f'<stop offset="0" stop-color="{LIGHT}" stop-opacity="0.32"/>'
       f'<stop offset="0.54" stop-color="{LIGHT}" stop-opacity="0.1"/>'
       f'<stop offset="0.93" stop-color="{LIGHT}" stop-opacity="0"/></radialGradient>'
       f'<circle cx="{GLOW / 2}" cy="{GLOW / 2}" r="{GLOW / 2}" fill="url(#g)"/>')

# La lumière, avec son trait fin
render("body.png", SIZE, SIZE,
       f'<radialGradient id="b" gradientUnits="userSpaceOnUse" cx="{SIZE * 0.42}" cy="{SIZE * 0.36}" '
       f'r="{SIZE * 0.864}">'
       f'<stop offset="0" stop-color="{mix(LIGHT, BG, 0.3)}"/>'
       f'<stop offset="0.7" stop-color="{mix(LIGHT, BG, 0.12)}"/></radialGradient>'
       f'<circle cx="{SIZE / 2}" cy="{SIZE / 2}" r="{SIZE / 2 - 0.5}" fill="url(#b)" '
       f'stroke="{LIGHT}" stroke-opacity="0.45" stroke-width="1"/>')


def eyes(name, shape, down=0):
    """Deux yeux, dans une image de la taille d'Airi"""
    gap = SIZE * 0.17
    width = SIZE * 0.07
    cx = SIZE / 2
    cy = SIZE * 0.47 + down
    body = ""
    for side in (-1, 1):
        x = cx + side * (gap + width) / 2
        if shape == "open":
            h = SIZE * 0.2
            body += (f'<rect x="{x - width / 2}" y="{cy - h / 2}" width="{width}" height="{h}" '
                     f'rx="{width / 2}" fill="{INK}"/>')
        elif shape == "closed":
            body += (f'<rect x="{x - width / 2}" y="{cy + 1}" width="{width}" height="2" '
                     f'rx="1" fill="{INK}"/>')
        else:
            w = SIZE * 0.13
            h = SIZE * 0.08
            body += (f'<path d="M{x - w / 2 + 1} {cy + h / 2} A{w / 2 - 1} {h - 1} 0 0 1 {x + w / 2 - 1} {cy + h / 2}" '
                     f'fill="none" stroke="{INK}" stroke-width="2" stroke-linecap="round"/>')
    render(name, SIZE, SIZE, body)


eyes("eyes-open.png", "open")
eyes("eyes-down.png", "open", SIZE * 0.06)
eyes("eyes-closed.png", "closed")
eyes("eyes-happy.png", "happy")

# L'anneau : des morceaux d'arc, allumés un à un depuis le haut
radius = RING / 2 - 1
for index in range(SEGMENTS):
    start = -math.pi / 2 + index * 2 * math.pi / SEGMENTS
    end = start + 2 * math.pi / SEGMENTS + 0.01
    x1, y1 = RING / 2 + radius * math.cos(start), RING / 2 + radius * math.sin(start)
    x2, y2 = RING / 2 + radius * math.cos(end), RING / 2 + radius * math.sin(end)
    render(f"ring{index}.png", RING, RING,
           f'<path d="M{x1:.2f} {y1:.2f} A{radius} {radius} 0 0 1 {x2:.2f} {y2:.2f}" fill="none" '
           f'stroke="{LIGHT}" stroke-opacity="0.55" stroke-width="1"/>')

# ── La phrase du disque ──────────────────────────────────
render("line.png", 340, 1, f'<rect width="340" height="1" fill="{LINE}"/>')
render("line-focus.png", 340, 1, f'<rect width="340" height="1" fill="{SOFT}"/>')
render("dot.png", 5, 5, f'<circle cx="2.5" cy="2.5" r="2.5" fill="{INK}"/>')


def text(content, size, color, spacing=0, weight=400):
    return (f'<text x="50%" y="70%" text-anchor="middle" font-family="Ubuntu" font-size="{size}" '
            f'font-weight="{weight}" letter-spacing="{spacing}" fill="{color}">{content}</text>')


# Le logo, « le mot » (design/calme/aura.html) : « nashi » en lettres fines,
# le point du i en lumière. Avances d'Ubuntu Light (pour 1 em) : « nash »
# 2,075, « ı » 0,237 ; le point est à 0,79 em au-dessus de la ligne de base.
def wordmark(em, ink, light):
    width = (2.075 + 0.237) * em
    x0 = (NAME_W - width) / 2
    baseline = NAME_H * 0.8
    dot_x = x0 + (2.075 + 0.237 / 2) * em
    dot_y = baseline - 0.79 * em
    radius = 0.1 * em
    return (f'<text x="{x0:.2f}" y="{baseline:.2f}" font-family="Ubuntu" font-weight="300" '
            f'font-size="{em}" fill="{ink}">nash&#x131;</text>'
            f'<circle cx="{dot_x:.2f}" cy="{dot_y:.2f}" r="{radius * 2.6:.2f}" fill="{light}" fill-opacity="0.12"/>'
            f'<circle cx="{dot_x:.2f}" cy="{dot_y:.2f}" r="{radius:.2f}" fill="{light}"/>')


NAME_W, NAME_H = 160, 40
render("name.png", NAME_W, NAME_H, wordmark(26, SOFT, LIGHT))

ENGLISH.mkdir(exist_ok=True)
for theme, words in ((THEME, {
        "ask.png": "phrase du disque",
        "disk.png": "Le disque est chiffré. Écris sa phrase, puis Entrée.",
        "bye.png": "À bientôt.",
}), (ENGLISH, {
        "ask.png": "disk passphrase",
        "disk.png": "The disk is encrypted. Type its passphrase, then Enter.",
        "bye.png": "See you soon.",
})):
    render("ask.png", 340, 30, text(words["ask.png"], 16, FAINT), theme)
    render("disk.png", 520, 24, text(words["disk.png"], 13, FAINT), theme)
    render("bye.png", 320, 24, text(words["bye.png"], 13, FAINT), theme)
