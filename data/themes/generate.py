#!/usr/bin/env python3
"""Régénère la décoration de fenêtres Nashi."""

from pathlib import Path


ROOT = Path(__file__).resolve().parent


def generate_decoration(folder, background, edges, ink, muted, disabled):
    directory = ROOT / folder
    directory.mkdir(exist_ok=True)
    # Fond des fenêtres de Nashi : la barre de titre se fond dans l'appli.
    # Coins de 24 en haut et 18 en bas ; avec des bords de 6 (voir Nashirc),
    # le contenu carré reste à l'intérieur des arrondis.
    maximized = []
    frame = []
    for row, (prefix, edge) in enumerate(zip(("decoration", "decoration-inactive"), edges)):
        # (nom, x, y, forme extérieure couleur contour, intérieur en retrait d'un pixel)
        # Aucun trait : Qt compte leur épaisseur dans la taille de l'élément,
        # ce qui laisse des jours entre les morceaux répétés du cadre.
        parts = [
            ("topleft", 0, 0, "M0 24A24 24 0 0 1 24 0V56H0Z", "M1 24A23 23 0 0 1 24 1V56H1Z"),
            ("top", 24, 0, "M0 0H32V56H0Z", "M0 1H32V56H0Z"),
            ("topright", 56, 0, "M0 0A24 24 0 0 1 24 24V56H0Z", "M0 1A23 23 0 0 1 23 24V56H0Z"),
            ("left", 0, 56, "M0 0H24V12H0Z", "M1 0H24V12H1Z"),
            ("right", 56, 56, "M0 0H24V12H0Z", "M0 0H23V12H0Z"),
            ("bottomleft", 0, 68, "M0 0H24V24H18A18 18 0 0 1 0 6Z", "M1 0H24V23H18A17 17 0 0 1 1 6Z"),
            ("bottom", 24, 68, "M0 0H32V24H0Z", "M0 0H32V23H0Z"),
            ("bottomright", 56, 68, "M0 0H24V6A18 18 0 0 1 6 24H0Z", "M0 0H23V6A17 17 0 0 1 6 23H0Z"),
        ]
        for name, x, y, outer, inner in parts:
            frame.append(f'<g id="{prefix}-{name}" transform="translate({x} {y + row * 100})">'
                         f'<path d="{outer}" fill="{edge}"/>'
                         f'<path d="{inner}" fill="{background}"/></g>')
        frame.append(f'<rect id="{prefix}-center" x="24" y="{56 + row * 100}" width="32" height="12" opacity="0"/>')
        maximized.append(f'<rect id="decoration-maximized{prefix.removeprefix("decoration")}-center"'
                         f' x="90" y="{row * 100}" width="40" height="40" fill="{background}"/>')
    write_svg(directory / "decoration.svg", 130, 192, frame + maximized)

    glyphs = {
        # Au trait et arrondis, comme kit/icons
        "close": "M9 9l6 6M15 9l-6 6",
        "minimize": "M8.5 12h7",
        "maximize": "M10.5 8.5h3a2 2 0 0 1 2 2v3a2 2 0 0 1-2 2h-3a2 2 0 0 1-2-2v-3a2 2 0 0 1 2-2Z",
        "restore": "M10 10.5h2a1.5 1.5 0 0 1 1.5 1.5v2a1.5 1.5 0 0 1-1.5 1.5h-2A1.5 1.5 0 0 1 8.5 14v-2a1.5 1.5 0 0 1 1.5-1.5ZM11 8.5h2.5a2 2 0 0 1 2 2V13",
        "help": "M9 9a3 3 0 1 1 3 3v1m0 3h.01",
        "alldesktops": "M8 8h8v8H8Zm4 2v4m-2-2h4",
        "keepabove": "M7 13l5-5 5 5M7 17h10",
        "keepbelow": "M7 11l5 5 5-5M7 7h10",
        "shade": "M7 16h10M7 12l5-5 5 5",
        "appmenu": "M7 8h10M7 12h10M7 16h10",
    }
    for button, glyph in glyphs.items():
        # (état, voile de la pastille, couleur du pictogramme)
        states = [
            ("active", 0.1, ink),
            ("inactive", 0.05, muted),
            ("hover", 0.15, ink),
            ("pressed", 0.3, ink),
            ("deactivated", 0.05, disabled),
        ]
        elements = []
        for index, (state, veil, color) in enumerate(states):
            paint = (f'fill="none" stroke="{color}" stroke-width="1.6"'
                     ' stroke-linecap="round" stroke-linejoin="round"')
            elements.extend([
                f'<g id="{state}-center" transform="translate({24 * index} 0)">',
                f'<circle cx="12" cy="12" r="12" fill="{ink}" fill-opacity="{veil}"/>',
                f'<path d="{glyph}" {paint}/>',
                '</g>',
            ])
        write_svg(directory / f"{button}.svg", 24 * len(states), 24, elements)


def write_svg(path, width, height, elements):
    content = "\n  ".join(elements)
    path.write_text(f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}">\n'
                    f'  {content}\n</svg>\n', encoding="utf-8")


def generate_light_settings():
    """Réglages et description du thème clair, dérivés du thème sombre."""
    dark, light = ROOT / "decoration", ROOT / "decoration-light"
    rc = (dark / "Nashirc").read_text(encoding="utf-8")
    rc = rc.replace("233,233,240,255", "37,36,58,255").replace("166,168,185,255", "104,103,122,255")
    (light / "NashiLightrc").write_text(rc, encoding="utf-8")
    metadata = (dark / "metadata.desktop").read_text(encoding="utf-8")
    metadata = metadata.replace("Name=Nashi\n", "Name=Nashi Light\n", 1)
    metadata = metadata.replace("PluginInfo-Name=Nashi\n", "PluginInfo-Name=NashiLight\n")
    (light / "metadata.desktop").write_text(metadata, encoding="utf-8")


if __name__ == "__main__":
    generate_decoration("decoration", "#20212b", ("#4d4a66", "#383746"),
                        "#f0e9ff", "#aaa4ba", "#6d687c")
    generate_decoration("decoration-light", "#f9f8ff", ("#bdb8d4", "#d2cfe0"),
                        "#25243a", "#68677a", "#a9a7b8")
    generate_light_settings()
