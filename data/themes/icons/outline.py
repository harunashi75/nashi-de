"""Contours -> aplats, pour les icônes symboliques.

GTK ne recolore que le remplissage (« fill ») des symboliques : un trait
(« stroke ») est ignoré et l'icône reste invisible. Les glyphes Nashi sont
dessinés au trait ; ce module les convertit en formes pleines, que KDE et GTK
recolorent tous les deux.
"""

import math
import re
import xml.etree.ElementTree as ET

NS = "http://www.w3.org/2000/svg"
INHERITED = ("fill", "fill-opacity", "stroke", "stroke-opacity", "stroke-width")
TOKEN = re.compile(r"[MmLlHhVvCcSsQqTtAaZz]|-?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?")
ARGS = {"M": 2, "L": 2, "H": 1, "V": 1, "C": 6, "S": 4, "Q": 4, "T": 2, "A": 7, "Z": 0}


def arc_points(p0, rx, ry, phi, large, sweep, p1):
    """Points d'un arc SVG (conversion extrémités -> centre)."""
    if p0 == p1:
        return []
    rx, ry = abs(rx), abs(ry)
    if rx == 0 or ry == 0:
        return [p1]
    cos, sin = math.cos(phi), math.sin(phi)
    dx, dy = (p0[0] - p1[0]) / 2, (p0[1] - p1[1]) / 2
    x1, y1 = cos * dx + sin * dy, -sin * dx + cos * dy
    scale = x1 * x1 / (rx * rx) + y1 * y1 / (ry * ry)
    if scale > 1:
        rx, ry = rx * math.sqrt(scale), ry * math.sqrt(scale)
    num = rx * rx * ry * ry - rx * rx * y1 * y1 - ry * ry * x1 * x1
    den = rx * rx * y1 * y1 + ry * ry * x1 * x1
    coef = math.sqrt(max(0, num / den)) * (-1 if large == sweep else 1)
    cx1, cy1 = coef * rx * y1 / ry, -coef * ry * x1 / rx
    cx = cos * cx1 - sin * cy1 + (p0[0] + p1[0]) / 2
    cy = sin * cx1 + cos * cy1 + (p0[1] + p1[1]) / 2

    def angle(ux, uy, vx, vy):
        return math.atan2(ux * vy - uy * vx, ux * vx + uy * vy)

    start = angle(1, 0, (x1 - cx1) / rx, (y1 - cy1) / ry)
    delta = angle((x1 - cx1) / rx, (y1 - cy1) / ry, (-x1 - cx1) / rx, (-y1 - cy1) / ry)
    if not sweep and delta > 0:
        delta -= 2 * math.pi
    elif sweep and delta < 0:
        delta += 2 * math.pi
    steps = max(4, int(abs(delta) / (math.pi / 16)) + 1)
    points = []
    for i in range(1, steps + 1):
        t = start + delta * i / steps
        x, y = rx * math.cos(t), ry * math.sin(t)
        points.append((cos * x - sin * y + cx, sin * x + cos * y + cy))
    points[-1] = p1
    return points


def bezier(points, steps=14):
    out = []
    for i in range(1, steps + 1):
        t = i / steps
        n = len(points) - 1
        layer = list(points)
        for _ in range(n):
            layer = [((1 - t) * a[0] + t * b[0], (1 - t) * a[1] + t * b[1]) for a, b in zip(layer, layer[1:])]
        out.append(layer[0])
    return out


def subpaths(d):
    """Liste de (points, fermé) pour un attribut « d »."""
    tokens = TOKEN.findall(d)
    result, current = [], []
    closed = False
    pos = start = (0.0, 0.0)
    last_control, last_cmd = None, ""
    i = 0
    cmd = ""
    while i < len(tokens):
        if tokens[i].isalpha():
            cmd = tokens[i]
            i += 1
            if cmd in "Zz":
                if current:
                    result.append((current, True))
                    current = []
                pos = start
                last_cmd = "Z"
                continue
        count = ARGS[cmd.upper()]
        values = [float(v) for v in tokens[i:i + count]]
        i += count
        rel = cmd.islower()
        upper = cmd.upper()
        ox, oy = pos if rel else (0.0, 0.0)
        if upper == "M":
            if current:
                result.append((current, False))
            pos = start = (values[0] + ox, values[1] + oy)
            current = [pos]
            cmd = "l" if rel else "L"
            continue
        if not current:
            current = [pos]
        if upper == "L":
            pos = (values[0] + ox, values[1] + oy)
            current.append(pos)
        elif upper == "H":
            pos = (values[0] + ox, pos[1])
            current.append(pos)
        elif upper == "V":
            pos = (pos[0], values[0] + oy)
            current.append(pos)
        elif upper in "CS":
            if upper == "C":
                c1 = (values[0] + ox, values[1] + oy)
                rest = values[2:]
            else:
                c1 = (2 * pos[0] - last_control[0], 2 * pos[1] - last_control[1]) \
                    if last_cmd in "CS" and last_control else pos
                rest = values
            c2 = (rest[0] + ox, rest[1] + oy)
            end = (rest[2] + ox, rest[3] + oy)
            current += bezier([pos, c1, c2, end])
            last_control, pos = c2, end
        elif upper in "QT":
            if upper == "Q":
                c1 = (values[0] + ox, values[1] + oy)
                rest = values[2:]
            else:
                c1 = (2 * pos[0] - last_control[0], 2 * pos[1] - last_control[1]) \
                    if last_cmd in "QT" and last_control else pos
                rest = values
            end = (rest[0] + ox, rest[1] + oy)
            current += bezier([pos, c1, end])
            last_control, pos = c1, end
        elif upper == "A":
            end = (values[5] + ox, values[6] + oy)
            current += arc_points(pos, values[0], values[1], math.radians(values[2]),
                                  values[3] != 0, values[4] != 0, end)
            pos = end
        last_cmd = upper
    if current:
        result.append((current, False))
    return result


def circle_path(cx, cy, rx, ry):
    return (f"M{cx - rx} {cy}A{rx} {ry} 0 1 0 {cx + rx} {cy}A{rx} {ry} 0 1 0 {cx - rx} {cy}z")


def rect_path(x, y, w, h, rx, ry):
    rx, ry = min(rx or ry, w / 2), min(ry or rx, h / 2)
    if not rx:
        return f"M{x} {y}h{w}v{h}h{-w}z"
    return (f"M{x + rx} {y}h{w - 2 * rx}a{rx} {ry} 0 0 1 {rx} {ry}v{h - 2 * ry}a{rx} {ry} 0 0 1 {-rx} {ry}"
            f"h{-(w - 2 * rx)}a{rx} {ry} 0 0 1 {-rx} {-ry}v{-(h - 2 * ry)}a{rx} {ry} 0 0 1 {rx} {-ry}z")


def area(points):
    return sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(points, points[1:] + points[:1])) / 2


def polygon(points):
    """Polygone orienté dans le même sens partout : l'union se fait au « nonzero »."""
    if area(points) < 0:
        points = points[::-1]
    return "M" + "L".join(f"{x:.2f} {y:.2f}" for x, y in points) + "z"


def stroke_shapes(parts, width):
    half = width / 2
    shapes = []

    def disc(p):
        shapes.append(polygon([(p[0] + half * math.cos(a * math.pi / 8), p[1] + half * math.sin(a * math.pi / 8))
                               for a in range(16)]))

    for points, closed in parts:
        points = [p for i, p in enumerate(points) if i == 0 or p != points[i - 1]]
        if closed and len(points) > 1 and points[0] == points[-1]:
            points = points[:-1]
        if len(points) == 1:
            disc(points[0])
            continue
        count = len(points)
        segments = [(points[i], points[(i + 1) % count]) for i in range(count if closed else count - 1)]
        for a, b in segments:
            length = math.hypot(b[0] - a[0], b[1] - a[1]) or 1
            nx, ny = -(b[1] - a[1]) / length * half, (b[0] - a[0]) / length * half
            shapes.append(polygon([(a[0] + nx, a[1] + ny), (b[0] + nx, b[1] + ny),
                                   (b[0] - nx, b[1] - ny), (a[0] - nx, a[1] - ny)]))
        # Jonctions et extrémités arrondies (inutiles sur une courbe lisse)
        for k, p in enumerate(points):
            if not closed and k in (0, count - 1):
                disc(p)
                continue
            a, b = points[k - 1], points[(k + 1) % count]
            v1 = (p[0] - a[0], p[1] - a[1])
            v2 = (b[0] - p[0], b[1] - p[1])
            turn = abs(math.atan2(v1[0] * v2[1] - v1[1] * v2[0], v1[0] * v2[0] + v1[1] * v2[1]))
            if turn > 0.12:
                disc(p)
    return "".join(shapes)


def translation(value):
    match = re.fullmatch(r"\s*translate\(\s*([-\d.]+)[ ,]+([-\d.]+)\s*\)\s*", value or "")
    return (float(match.group(1)), float(match.group(2))) if match else (0.0, 0.0)


def shift(parts, offset):
    return [([(x + offset[0], y + offset[1]) for x, y in points], closed) for points, closed in parts]


def convert(node, style, offset, out):
    style = {**style, **{k: node.get(k) for k in INHERITED if node.get(k) is not None}}
    offset = (offset[0] + translation(node.get("transform"))[0], offset[1] + translation(node.get("transform"))[1])
    tag = node.tag.removeprefix("{" + NS + "}")
    if tag in ("g", "svg"):
        for child in node:
            convert(child, style, offset, out)
        return
    number = lambda name, default=0.0: float(node.get(name, default))
    if tag == "path":
        d = node.get("d")
    elif tag == "circle":
        d = circle_path(number("cx"), number("cy"), number("r"), number("r"))
    elif tag == "ellipse":
        d = circle_path(number("cx"), number("cy"), number("rx"), number("ry"))
    elif tag == "rect":
        d = rect_path(number("x"), number("y"), number("width"), number("height"), number("rx"), number("ry"))
    else:
        return
    parts = shift(subpaths(d), offset)
    fill = style.get("fill", "black")
    stroke = style.get("stroke", "none")
    if fill != "none":
        opacity = style.get("fill-opacity")
        shape = "".join(("M" + "L".join(f"{x:.2f} {y:.2f}" for x, y in points) + "z") for points, _ in parts)
        out.append(f'<path d="{shape}"' + (f' fill-opacity="{opacity}"' if opacity else "") + "/>")
    if stroke != "none":
        opacity = style.get("stroke-opacity")
        shape = stroke_shapes(parts, float(style.get("stroke-width", 1)))
        out.append(f'<path d="{shape}"' + (f' fill-opacity="{opacity}"' if opacity else "") + "/>")


def outlined(svg_text, size=16):
    """SVG au trait -> SVG en aplats qui suit la couleur de texte du thème."""
    root = ET.fromstring(svg_text)
    out = []
    convert(root, {"fill": "black"}, (0.0, 0.0), out)
    box = root.get("viewBox", "0 0 24 24")
    return (f'<svg xmlns="{NS}" width="{size}" height="{size}" viewBox="{box}">\n'
            '  <style type="text/css" id="current-color-scheme">.ColorScheme-Text { color:#232629; }</style>\n'
            '  <g class="ColorScheme-Text" fill="currentColor">' + "".join(out) + "</g>\n</svg>\n")
