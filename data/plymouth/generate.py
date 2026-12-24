#!/usr/bin/env python3
"""Régénère les images de l'écran de démarrage Nashi, en Calme (rsvg-convert, Ubuntu).

Le même dessin qu'Airi dans kit/NAiriLight.qml : un halo, la poire du
logo et deux yeux, avec un anneau fin qui se ferme pendant le chargement.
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
SOFT = "#9d9b95"
FAINT = "#807e79"
LINE = "#2a2a2b"
LIGHT = "#e3c27e"
GLEAM = "#fff8e8"
EYES = "#1b1a1d"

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

# La poire (tracés de kit/NPear.qml, sur 100), 1,2 fois Airi, le milieu du
# fruit au milieu de l'image : la feuille dépasse en haut
PEAR = SIZE * 1.2
BODY = round(SIZE * 1.4)
render("body.png", BODY, BODY,
       f'<g transform="translate({(BODY - PEAR) / 2} {BODY / 2 - PEAR * 0.575}) scale({PEAR / 100})">'
       f'<radialGradient id="b" gradientUnits="userSpaceOnUse" cx="43.5" cy="46" r="57">'
       f'<stop offset="0" stop-color="{GLEAM}"/>'
       f'<stop offset="0.55" stop-color="{mix(GLEAM, LIGHT, 0.45)}"/>'
       f'<stop offset="1" stop-color="{LIGHT}"/></radialGradient>'
       f'<path fill="url(#b)" d="M50 27C54 23.5 62 21.5 69 23.5C84 28 92 42 91 58C90 79 72 93 50 93C28 93 10 79 9 58C8 42 16 28 31 23.5C38 21.5 46 23.5 50 27Z"/>'
       f'<path d="M50 30C49.5 21 51 13 57 6" fill="none" stroke="#b08a55" stroke-width="5" stroke-linecap="round"/>'
       f'<path fill="#9dbb6f" d="M55 17C60 6 74 3 84 8C79 19 66 23 55 17Z"/></g>')


def eyes(name, shape, down=0):
    """Deux yeux, dans une image de la taille d'Airi"""
    gap = SIZE * 0.17
    width = SIZE * 0.09
    cx = SIZE / 2
    cy = SIZE * 0.49 + down
    body = ""
    for side in (-1, 1):
        x = cx + side * (gap + width) / 2
        if shape == "open":
            h = SIZE * 0.2
            body += (f'<rect x="{x - width / 2}" y="{cy - h / 2}" width="{width}" height="{h}" '
                     f'rx="{width / 2}" fill="{EYES}"/>')
        elif shape == "closed":
            body += (f'<rect x="{x - width / 2}" y="{cy + 1}" width="{width}" height="2" '
                     f'rx="1" fill="{EYES}"/>')
        else:
            w = SIZE * 0.13
            h = SIZE * 0.08
            body += (f'<path d="M{x - w / 2 + 1} {cy + h / 2} A{w / 2 - 1} {h - 1} 0 0 1 {x + w / 2 - 1} {cy + h / 2}" '
                     f'fill="none" stroke="{EYES}" stroke-width="2" stroke-linecap="round"/>')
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


# Le nom sous la poire, comme dans kit/NLogo.qml
NAME_W, NAME_H = 160, 40
render("name.png", NAME_W, NAME_H,
       f'<text x="50%" y="{NAME_H * 0.7}" text-anchor="middle" font-family="Ubuntu" '
       f'font-weight="300" font-size="26" fill="{SOFT}">nashi os</text>')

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
