#!/usr/bin/env python3
"""Régénère la décoration de fenêtres Nashi (Calme : design/calme/apps.html)."""

from pathlib import Path


ROOT = Path(__file__).resolve().parent


def generate_decoration(folder, background, edges, ink, muted, disabled):
    directory = ROOT / folder
    directory.mkdir(exist_ok=True)
    # Calme : la barre de titre se fond dans l'appli, fine (36 de haut),
    # coins de 10. Avec des bords de 6 (voir Nashirc), le contenu carré
    # reste à l'intérieur des arrondis.
    r, h = 10, 36
    maximized = []
    frame = []
    for row, (prefix, edge) in enumerate(zip(("decoration", "decoration-inactive"), edges)):
        # (nom, x, y, forme extérieure couleur contour, intérieur en retrait d'un pixel)
        # Aucun trait : Qt compte leur épaisseur dans la taille de l'élément,
        # ce qui laisse des jours entre les morceaux répétés du cadre.
        parts = [
            ("topleft", 0, 0, f"M0 {r}A{r} {r} 0 0 1 {r} 0H24V{h}H0Z", f"M1 {r}A{r - 1} {r - 1} 0 0 1 {r} 1H24V{h}H1Z"),
            ("top", 24, 0, f"M0 0H32V{h}H0Z", f"M0 1H32V{h}H0Z"),
            ("topright", 56, 0, f"M0 0H{24 - r}A{r} {r} 0 0 1 24 {r}V{h}H0Z", f"M0 1H{24 - r}A{r - 1} {r - 1} 0 0 1 23 {r}V{h}H0Z"),
            ("left", 0, h, "M0 0H24V12H0Z", "M1 0H24V12H1Z"),
            ("right", 56, h, "M0 0H24V12H0Z", "M0 0H23V12H0Z"),
            ("bottomleft", 0, h + 12, f"M0 0H24V24H{r}A{r} {r} 0 0 1 0 {24 - r}Z", f"M1 0H24V23H{r}A{r - 1} {r - 1} 0 0 1 1 {24 - r}Z"),
            ("bottom", 24, h + 12, "M0 0H32V24H0Z", "M0 0H32V23H0Z"),
            ("bottomright", 56, h + 12, f"M0 0H24V{24 - r}A{r} {r} 0 0 1 {24 - r} 24H0Z", f"M0 0H23V{24 - r}A{r - 1} {r - 1} 0 0 1 {24 - r} 23H0Z"),
        ]
        for name, x, y, outer, inner in parts:
            frame.append(f'<g id="{prefix}-{name}" transform="translate({x} {y + row * 100})">'
                         f'<path d="{outer}" fill="{edge}"/>'
                         f'<path d="{inner}" fill="{background}"/></g>')
        frame.append(f'<rect id="{prefix}-center" x="24" y="{h + row * 100}" width="32" height="12" opacity="0"/>')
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
        # (état, voile de la pastille, couleur du pictogramme) : au repos,
        # un trait pâle sans pastille ; l'encre et un voile au survol
        states = [
            ("active", 0, muted),
            ("inactive", 0, disabled),
            ("hover", 0.08, ink),
            ("pressed", 0.16, ink),
            ("deactivated", 0, disabled),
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
    rc = rc.replace("157,155,149,255", "92,90,85,255").replace("128,126,121,255", "108,106,101,255")
    (light / "NashiLightrc").write_text(rc, encoding="utf-8")
    metadata = (dark / "metadata.desktop").read_text(encoding="utf-8")
    metadata = metadata.replace("Name=Nashi\n", "Name=Nashi Light\n", 1)
    metadata = metadata.replace("PluginInfo-Name=Nashi\n", "PluginInfo-Name=NashiLight\n")
    (light / "metadata.desktop").write_text(metadata, encoding="utf-8")


if __name__ == "__main__":
    # Papier, traits, encre, gris doux, gris pâle (Calme)
    generate_decoration("decoration", "#131314", ("#2a2a2b", "#222223"),
                        "#ecebe8", "#8d8b86", "#4a4946")
    generate_decoration("decoration-light", "#fbfbf9", ("#dddbd6", "#e6e4df"),
                        "#1c1c1b", "#7a7873", "#b9b7b1")
    generate_light_settings()
