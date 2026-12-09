#!/usr/bin/env python3
"""Régénère les images de l'écran de démarrage Nashi (rsvg-convert, Ubuntu).

Mêmes formes et couleurs que l'écran de connexion (NNight.qml, NHalo.qml),
pour que le démarrage s'enchaîne avec lui.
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


reach = 0.55 * math.hypot(1920, 1080) / 2
render("background.png", 1920, 1080,
       radial(960, 540, reach, [(0, "#8c74ff", 0.12), (1, "#8c74ff", 0)])
       + '<rect width="1920" height="1080" fill="#08070d"/>'
       + '<rect width="1920" height="1080" fill="url(#g)"/>')

# Lueur à part : le script fait varier son opacité
render("halo.png", 292, 292,
       radial(146, 146, 146, [(0, "#c5b5ff", 0.33), (0.5, "#c5b5ff", 0.2), (1, "#c5b5ff", 0)])
       + '<circle cx="146" cy="146" r="146" fill="url(#g)"/>')

render("logo.png", 134, 134,
       '<circle cx="67" cy="67" r="65.5" fill="#14121e" stroke="#c5b5ff" stroke-opacity="0.53"/>'
       '<text x="67" y="86" text-anchor="middle" font-family="Ubuntu" font-weight="300" '
       'font-size="53" fill="#c5b5ff">N</text>')

render("name.png", 240, 48,
       '<text x="126" y="34" text-anchor="middle" font-family="Ubuntu" font-weight="300" '
       'font-size="28" letter-spacing="12" fill="#f3f0ff">NASHI</text>')

for name, color in (("dot.png", "#c5b5ff"), ("bullet.png", "#f3f0ff")):
    render(name, 14, 14, f'<circle cx="7" cy="7" r="5" fill="{color}"/>')
