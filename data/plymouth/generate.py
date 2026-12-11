#!/usr/bin/env python3
"""Régénère les images de l'écran de démarrage Nashi (rsvg-convert, Ubuntu).

Style de Nashi Vision : la nuit, une aura qui respire en bas, la marque et son
point en haut à gauche, et la barre « Demande » qui sert de progression.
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


render("background.png", 16, 16, '<rect width="16" height="16" fill="#08070d"/>')

# Aura du bas : une ellipse de lavande, dont le script fait varier l'opacité
render("aura.png", 1100, 640,
       radial(0, 0, 1, [(0, "#c5b5ff", 0.3), (0.55, "#c5b5ff", 0.08), (1, "#c5b5ff", 0)])
       .replace('r="1"', 'r="1" gradientTransform="translate(550 320) scale(550 320)"')
       + '<rect width="1100" height="640" fill="url(#g)"/>')

# Lueur à part : le script fait varier son opacité
render("halo.png", 292, 292,
       radial(146, 146, 146, [(0, "#c5b5ff", 0.33), (0.5, "#c5b5ff", 0.2), (1, "#c5b5ff", 0)])
       + '<circle cx="146" cy="146" r="146" fill="url(#g)"/>')

# Le logo vient du kit : une seule source pour tout le système
subprocess.run(["rsvg-convert", "--width=134", "--height=134", f"--output={THEME / 'logo.png'}",
                str(THEME.parents[2] / "kit" / "nashi-logo.svg")], check=True)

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
