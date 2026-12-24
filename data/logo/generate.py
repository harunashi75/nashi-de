#!/usr/bin/env python3
"""Régénère le logo de Nashi OS hors du QML : data/logo/nashi-os.svg et le
logo de fastfetch en demi-blocs (rsvg-convert, Pillow).

Mêmes tracés que kit/NPear.qml, sur 100, à l'accent « poire ».
"""

import io
import subprocess
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
FASTFETCH = HERE.parent / "fastfetch" / "nashi-os.txt"

# 26 colonnes sur 13 lignes : deux pixels par caractère
WIDTH = 26

SVG = """<svg xmlns="http://www.w3.org/2000/svg" width="128" height="128" viewBox="0 0 100 100">
  <!-- Le logo de Nashi OS : la poire aux yeux d'Airi. Produit par data/logo/generate.py -->
  <radialGradient id="lit" gradientUnits="userSpaceOnUse" cx="43.5" cy="46" r="57">
    <stop stop-color="#fff8e8"/>
    <stop offset=".55" stop-color="#f0dab0"/>
    <stop offset="1" stop-color="#e3c27e"/>
  </radialGradient>
  <path fill="url(#lit)" d="M50 27C54 23.5 62 21.5 69 23.5C84 28 92 42 91 58C90 79 72 93 50 93C28 93 10 79 9 58C8 42 16 28 31 23.5C38 21.5 46 23.5 50 27Z"/>
  <path d="M39.25 52.25v8.5M60.75 52.25v8.5" stroke="#1b1a1d" stroke-width="8.5" stroke-linecap="round"/>
  <path d="M50 30C49.5 21 51 13 57 6" fill="none" stroke="#b08a55" stroke-width="5" stroke-linecap="round"/>
  <path fill="#9dbb6f" d="M55 17C60 6 74 3 84 8C79 19 66 23 55 17Z"/>
</svg>
"""


def terminal_logo():
    png = subprocess.run(["rsvg-convert", "-w", str(WIDTH * 4), "-h", str(WIDTH * 4)],
                         input=SVG.encode(), capture_output=True, check=True).stdout
    image = Image.open(io.BytesIO(png)).convert("RGBA").resize((WIDTH, WIDTH), Image.BOX)

    def pixel(x, y):
        *color, alpha = image.getpixel((x, y))
        return color if alpha > 105 else None

    lines = []
    for y in range(0, WIDTH, 2):
        line = ""
        for x in range(WIDTH):
            top, bottom = pixel(x, y), pixel(x, y + 1)
            if top and bottom:
                line += "\x1b[38;2;%d;%d;%d;48;2;%d;%d;%dm▀\x1b[0m" % (*top, *bottom)
            elif top or bottom:
                line += "\x1b[38;2;%d;%d;%dm%s\x1b[0m" % (*(top or bottom), "▀" if top else "▄")
            else:
                line += " "
        lines.append(line)
    # Les lignes vides du haut et du bas ne décalent pas le texte
    while not lines[0].strip():
        lines.pop(0)
    while not lines[-1].strip():
        lines.pop()
    return "\n".join(lines) + "\n"


(HERE / "nashi-os.svg").write_text(SVG)
FASTFETCH.write_text(terminal_logo())
