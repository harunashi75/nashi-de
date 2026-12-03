#!/usr/bin/env python3
"""Régénère la décoration de fenêtres Nashi."""

from pathlib import Path


ROOT = Path(__file__).resolve().parent


def generate_decoration():
    directory = ROOT / "decoration"
    frame = []
    for row, (prefix, color, edge) in enumerate([
        ("decoration", "#252337", "#655780"),
        ("decoration-inactive", "#25252e", "#494751"),
    ]):
        frame.append(f'<g transform="translate(0 {row * 70})" fill="{color}">')
        frame.extend([
            f'<path id="{prefix}-topleft" d="M0 41V13Q0 0 12 0V41Z"/>',
            f'<rect id="{prefix}-top" x="12" width="32" height="41"/>',
            f'<path id="{prefix}-topright" d="M44 41V0Q56 0 56 13V41Z"/>',
            f'<rect id="{prefix}-left" y="41" width="12" height="12" fill="{edge}"/>',
            f'<rect id="{prefix}-right" x="44" y="41" width="12" height="12" fill="{edge}"/>',
            f'<rect id="{prefix}-center" x="12" y="41" width="32" height="12" opacity="0"/>',
            f'<rect id="{prefix}-bottomleft" y="53" width="12" height="4" fill="{edge}"/>',
            f'<rect id="{prefix}-bottom" x="12" y="53" width="32" height="4" fill="{edge}"/>',
            f'<rect id="{prefix}-bottomright" x="44" y="53" width="12" height="4" fill="{edge}"/>',
            '</g>',
        ])
    frame.append('<rect id="decoration-maximized-center" x="64" width="40" height="40" fill="#252337"/>')
    frame.append('<rect id="decoration-maximized-inactive-center" x="64" y="70" width="40" height="40" fill="#25252e"/>')
    write_svg(directory / "decoration.svg", 104, 140, frame)

    glyphs = {
        # Pleins, comme les pictogrammes Adwaita
        "close": "M8 9.4L9.4 8l2.6 2.6L14.6 8 16 9.4 13.4 12l2.6 2.6-1.4 1.4-2.6-2.6L9.4 16 8 14.6l2.6-2.6Z",
        "minimize": "M8 14h8v2H8Z",
        "maximize": "M8 8h8v8H8Zm2 2v4h4v-4Z",
        "restore": "M9 9h6v6H9Zm2 2v2h2v-2Z",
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
            ("active", 0.1, "#f0e9ff"),
            ("inactive", 0.05, "#aaa4ba"),
            ("hover", 0.15, "#f0e9ff"),
            ("pressed", 0.3, "#f0e9ff"),
            ("deactivated", 0.05, "#6d687c"),
        ]
        filled = button in ("close", "minimize", "maximize", "restore")
        elements = []
        for index, (state, veil, color) in enumerate(states):
            paint = (f'fill="{color}" fill-rule="evenodd"' if filled else
                     f'fill="none" stroke="{color}" stroke-width="1.6"'
                     ' stroke-linecap="round" stroke-linejoin="round"')
            elements.extend([
                f'<g id="{state}-center" transform="translate({24 * index} 0)">',
                f'<circle cx="12" cy="12" r="12" fill="#f0e9ff" fill-opacity="{veil}"/>',
                f'<path d="{glyph}" {paint}/>',
                '</g>',
            ])
        write_svg(directory / f"{button}.svg", 24 * len(states), 24, elements)


def write_svg(path, width, height, elements):
    content = "\n  ".join(elements)
    path.write_text(f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}">\n'
                    f'  {content}\n</svg>\n', encoding="utf-8")


if __name__ == "__main__":
    generate_decoration()
