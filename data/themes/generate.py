#!/usr/bin/env python3
"""Régénère les thèmes Nashi. Les curseurs utilisent Pycairo."""

import math
import struct
from pathlib import Path

import cairo


ROOT = Path(__file__).resolve().parent
INK = (0.13, 0.09, 0.24)
LILAC = (0.78, 0.71, 1.0)


def path(context, points, closed=False):
    context.move_to(*points[0])
    for point in points[1:]:
        context.line_to(*point)
    if closed:
        context.close_path()


def draw_cursor(context, shape, frame):
    context.set_line_join(cairo.LINE_JOIN_ROUND)
    context.set_line_cap(cairo.LINE_CAP_ROUND)

    if shape == "left_ptr":
        path(context, [(5, 3), (25, 19), (16, 20), (19, 27), (15, 29), (11, 21), (5, 26)], True)
    elif shape == "hand2":
        path(context, [(11, 17), (11, 6), (12, 4), (14, 4), (16, 6), (16, 14),
                       (19, 12), (22, 14), (25, 14), (27, 17), (27, 22),
                       (23, 29), (14, 29), (7, 21), (7, 18), (9, 17)], True)
    elif shape == "progress":
        context.save()
        context.scale(0.72, 0.72)
        draw_cursor(context, "left_ptr", 0)
        context.restore()
        context.translate(23, 23)
        context.scale(0.56, 0.56)
        context.translate(-16, -16)
        draw_cursor(context, "wait", frame)
        return
    elif shape == "wait":
        context.set_line_width(4.8)
        context.set_source_rgb(*INK)
        context.arc(16, 16, 10, 0, 2 * math.pi)
        context.stroke()
        context.set_line_width(2.6)
        context.set_source_rgb(*LILAC)
        context.arc(16, 16, 10, frame * math.pi / 4, (frame + 5.5) * math.pi / 4)
        context.stroke()
        return
    elif shape == "not-allowed":
        context.arc(16, 16, 10, 0, 2 * math.pi)
        context.new_sub_path()
        path(context, [(9, 9), (23, 23)])
    elif shape == "xterm":
        path(context, [(11, 6), (16, 8), (21, 6)])
        path(context, [(16, 8), (16, 24)])
        path(context, [(11, 26), (16, 24), (21, 26)])
    elif shape == "crosshair":
        for segment in [[(16, 4), (16, 12)], [(16, 20), (16, 28)],
                        [(4, 16), (12, 16)], [(20, 16), (28, 16)]]:
            path(context, segment)
    else:
        context.translate(16, 16)
        rotation = {"ew-resize": 0, "ns-resize": 90, "nwse-resize": 45, "nesw-resize": -45}
        for angle in [0, 90] if shape == "move" else [rotation[shape]]:
            context.save()
            context.rotate(math.radians(angle))
            path(context, [(-12, 0), (12, 0)])
            path(context, [(-7, -5), (-12, 0), (-7, 5)])
            path(context, [(7, -5), (12, 0), (7, 5)])
            context.restore()

    filled = shape in ("left_ptr", "hand2")
    if filled:
        context.set_source_rgb(*LILAC)
        context.fill_preserve()
    context.set_line_width(2 if filled else 5)
    context.set_source_rgb(*INK)
    context.stroke_preserve()
    if not filled:
        context.set_line_width(2.2)
        context.set_source_rgb(*LILAC)
        context.stroke()


def xcursor(shape, hot_x, hot_y):
    image_type = 0xFFFD0002
    images = []
    for size in (24, 32, 48, 64):
        scale = size / 32
        for frame in range(8 if shape in ("wait", "progress") else 1):
            surface = cairo.ImageSurface(cairo.FORMAT_ARGB32, size, size)
            context = cairo.Context(surface)
            context.scale(scale, scale)
            draw_cursor(context, shape, frame)
            surface.flush()
            pixels = bytes(surface.get_data())
            header = struct.pack("<9I", 36, image_type, size, 1, size, size,
                                 round(hot_x * scale), round(hot_y * scale), 90)
            images.append((size, header + struct.pack("<%dI" % (size * size),
                                                     *struct.unpack("=%dI" % (size * size), pixels))))

    result = bytearray(struct.pack("<4s3I", b"Xcur", 16, 0x10000, len(images)))
    offset = 16 + 12 * len(images)
    for size, image in images:
        result.extend(struct.pack("<3I", image_type, size, offset))
        offset += len(image)
    for _, image in images:
        result.extend(image)
    return result


def generate_cursors():
    directory = ROOT / "cursor" / "cursors"
    directory.mkdir(parents=True, exist_ok=True)
    aliases = {
        "left_ptr": ("default", "arrow", "top_left_arrow"),
        "hand2": ("pointer", "pointing_hand", "hand", "hand1", "e29285e634086352946a0e7090d73106"),
        "xterm": ("text", "ibeam", "vertical-text"),
        "crosshair": ("cross", "tcross"),
        "move": ("all-scroll", "size_all", "fleur"),
        "wait": ("watch",),
        "progress": ("left_ptr_watch", "half-busy", "08e8e1c95fe2fc01f976f1e063a24ccd"),
        "not-allowed": ("forbidden", "no-drop", "dnd-none", "03b6e0fcb3499374a867c041f52298f0"),
        "ew-resize": ("size_hor", "sb_h_double_arrow", "left_side", "right_side", "e-resize", "w-resize",
                      "col-resize", "028006030e0e7ebffc7f7070c0600140"),
        "ns-resize": ("size_ver", "sb_v_double_arrow", "top_side", "bottom_side", "n-resize", "s-resize",
                      "row-resize", "00008160000006810000408080010102"),
        "nwse-resize": ("size_fdiag", "top_left_corner", "bottom_right_corner", "nw-resize", "se-resize",
                        "c7088f0f3e6c8088236ef8e1e3e70000"),
        "nesw-resize": ("size_bdiag", "top_right_corner", "bottom_left_corner", "ne-resize", "sw-resize",
                        "fcf1c3c7cd4491d801f1e1c78f100000"),
    }
    for name, names in aliases.items():
        hotspot = {"left_ptr": (5, 3), "hand2": (13, 4), "progress": (4, 2)}.get(name, (16, 16))
        (directory / name).write_bytes(xcursor(name, *hotspot))
        for other in names:
            alias = directory / other
            alias.unlink(missing_ok=True)
            alias.symlink_to(name)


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
        "close": "M8 8l8 8m0-8l-8 8",
        "minimize": "M7.5 12h9",
        "maximize": "M8 8h8v8H8Z",
        "restore": "M7 10h7v7H7Zm3 0V7h7v7h-3",
        "help": "M9 9a3 3 0 1 1 3 3v1m0 3h.01",
        "alldesktops": "M8 8h8v8H8Zm4 2v4m-2-2h4",
        "keepabove": "M7 13l5-5 5 5M7 17h10",
        "keepbelow": "M7 11l5 5 5-5M7 7h10",
        "shade": "M7 16h10M7 12l5-5 5 5",
        "appmenu": "M7 8h10M7 12h10M7 16h10",
    }
    for button, glyph in glyphs.items():
        states = [
            ("active", "#3b354d", "#f0e9ff"),
            ("inactive", "#35343f", "#aaa4ba"),
            ("hover", "#f0a4ba" if button == "close" else "#c5b5ff", "#21183d"),
            ("pressed", "#d885a2" if button == "close" else "#a995ed", "#21183d"),
            ("deactivated", "#2d2b36", "#6d687c"),
        ]
        elements = []
        for index, (state, fill, stroke) in enumerate(states):
            elements.extend([
                f'<g id="{state}-center" transform="translate({24 * index} 0)">',
                f'<circle cx="12" cy="12" r="11" fill="{fill}"/>',
                f'<path d="{glyph}" fill="none" stroke="{stroke}" stroke-width="1.6"'
                ' stroke-linecap="round" stroke-linejoin="round"/>',
                '</g>',
            ])
        write_svg(directory / f"{button}.svg", 24 * len(states), 24, elements)


def write_svg(path, width, height, elements):
    content = "\n  ".join(elements)
    path.write_text(f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}">\n'
                    f'  {content}\n</svg>\n', encoding="utf-8")


if __name__ == "__main__":
    generate_cursors()
    generate_decoration()
