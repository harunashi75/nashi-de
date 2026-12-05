#!/usr/bin/env python3
"""Génère le thème d'icônes Nashi (dossiers, types de fichiers, symboliques).

Usage : generate.py <dossier de sortie>

Les noms couverts viennent de la base MIME du système : chaque type connu
devient un lien vers l'icône de sa famille. Le reste du thème est hérité de
Breeze.
"""

import shutil
import sys
from pathlib import Path

MIME = Path("/usr/share/mime")
BREEZE = Path("/usr/share/icons/breeze/mimetypes")


def svg(*elements):
    body = "\n  ".join(elements)
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="64" height="64" viewBox="0 0 64 64">\n'
            f'  {body}\n</svg>\n')


def gradient(top, bottom):
    return (f'<defs><linearGradient id="g" x1="0" y1="0" x2="0.4" y2="1">'
            f'<stop stop-color="{top}"/><stop offset="1" stop-color="{bottom}"/></linearGradient></defs>')


def line(path, color, width=3):
    return (f'<path d="{path}" fill="none" stroke="{color}" stroke-width="{width}"'
            ' stroke-linecap="round" stroke-linejoin="round"/>')


def solid(path, color):
    return f'<path d="{path}" fill="{color}"/>'


# ---------------------------------------------------------------- Dossiers

BACK, TOP, BOTTOM, MARK = "#8676d6", "#d3c9ff", "#b2a2fb", "#4a3d82"

# Symboles centrés en (32, 37)
EMBLEMS = {
    "documents": line("M26 29h8l4 4v12H26z M30 37h4 M30 41h4", MARK, 2.5),
    "download": line("M32 29v13 M26 37l6 6 6-6 M25 47h14", MARK),
    "music": line("M29 43V31l11-2v12", MARK) + solid(
        "M25.5 43a3.5 3 0 1 0 7 0a3.5 3 0 1 0-7 0M36.5 41a3.5 3 0 1 0 7 0a3.5 3 0 1 0-7 0", MARK),
    "pictures": line("M23 45l7-9 5 6 3-3 4 6z", MARK, 2.5) + f'<circle cx="38" cy="31" r="3" fill="{MARK}"/>',
    "videos": solid("M27 29.5l14 8-14 8z", MARK),
    "desktop": line("M23 30h18v12H23z M32 42v5 M27 47h10", MARK, 2.5),
    "home": line("M23 38l9-9 9 9 M26 36v11h12V36", MARK),
    "public": line("M32 28a10 10 0 1 0 .1 0z M22 38h20 M32 28c-7 6-7 14 0 20 M32 28c7 6 7 14 0 20", MARK, 2),
    "templates": line("M26 30h12v16H26z M29 38h6 M32 35v6", MARK, 2.5),
    "network": line("M32 34v6 M23 45v-5h18v5", MARK, 2.5) + solid("M27 27h10v8H27z M19 44h8v6h-8z M37 44h8v6h-8z", MARK),
    "development": line("M28 31l-6 7 6 7 M36 31l6 7-6 7", MARK),
    "games": line("M25 33h14a6 6 0 0 1 0 12l-4-3h-6l-4 3a6 6 0 0 1 0-12z M27 36v4 M25 38h4", MARK, 2.5),
}


def folder(emblem=None, opened=False):
    parts = [gradient(TOP, BOTTOM),
             solid("M6 15a5 5 0 0 1 5-5h13l6 6h23a5 5 0 0 1 5 5v28H6z", BACK)]
    if opened:
        parts.append(solid("M11 20h42v14H11z", "#f9f8ff"))
        parts.append(solid("M13 27h46a3 3 0 0 1 2.9 3.800L56 51a5 5 0 0 1-4.800 3.500H11A5 5 0 0 1 6 49.500z",
                           "url(#g)"))
    else:
        parts.append(solid("M6 24a4 4 0 0 1 4-4h44a4 4 0 0 1 4 4v25.500a5 5 0 0 1-5 5H11a5 5 0 0 1-5-5z",
                           "url(#g)"))
    if emblem:
        parts.append(EMBLEMS[emblem])
    return svg(*parts)


def trash(full=False):
    parts = [gradient(TOP, BOTTOM)]
    if full:
        parts.append(solid("M18 18l6-10 12 4 8-4 3 11z", "#f9f8ff"))
    parts += [
        solid("M13 20h38l-3.500 33a5 5 0 0 1-5 4.500h-21a5 5 0 0 1-5-4.500z", "url(#g)"),
        solid("M11 15h42a2 2 0 0 1 2 2v4H9v-4a2 2 0 0 1 2-2z", BACK),
        line("M25 29v19 M32 29v19 M39 29v19", MARK),
    ]
    if not full:
        parts.append(line("M25 14v-3a2 2 0 0 1 2-2h10a2 2 0 0 1 2 2v3", BACK, 4))
    return svg(*parts)


PLACES = {
    "folder": (folder(), ["inode-directory"]),
    "folder-open": (folder(opened=True), ["document-open-folder"]),
    "folder-documents": (folder("documents"), []),
    "folder-download": (folder("download"), ["folder-downloads"]),
    "folder-music": (folder("music"), ["folder-sound"]),
    "folder-pictures": (folder("pictures"), ["folder-images", "folder-image"]),
    "folder-videos": (folder("videos"), ["folder-video"]),
    "user-desktop": (folder("desktop"), ["folder-desktop"]),
    "user-home": (folder("home"), ["folder-home"]),
    "folder-publicshare": (folder("public"), ["folder-public"]),
    "folder-templates": (folder("templates"), []),
    "folder-network": (folder("network"), ["folder-remote", "network-workgroup", "folder-cloud"]),
    "folder-development": (folder("development"), ["folder-git"]),
    "folder-games": (folder("games"), []),
    "user-trash": (trash(), []),
    "user-trash-full": (trash(full=True), []),
}


# ---------------------------------------------------------------- Fichiers

def page(color, symbol):
    return svg(
        gradient("#ffffff", "#eae8f4"),
        '<path d="M15 4h25l15 15v36a5 5 0 0 1-5 5H15a5 5 0 0 1-5-5V9a5 5 0 0 1 5-5z"'
        ' fill="url(#g)" stroke="#8d89a8" stroke-width="1.5"/>',
        solid("M40 4l15 15H44a4 4 0 0 1-4-4z", color),
        f'<rect x="16" y="27" width="33" height="27" rx="7" fill="{color}"/>',
        symbol,
    )


INK = "#21183d"

# famille : (couleur, symbole centré en (32.5, 40.5))
FILES = {
    "generic": ("#b9b7c9", line("M25 36h15 M25 41h15 M25 46h9", INK)),
    "text": ("#d6bb91", line("M24 34h17 M24 40h17 M24 46h11", INK)),
    "script": ("#9fdcb4", line("M28 34l-6 6.500 6 6.500 M37 34l6 6.500-6 6.500", INK)),
    "html": ("#f4ae8c", line("M26 34l-5 6.500 5 6.500 M39 34l5 6.500-5 6.500 M35 33l-5 15", INK, 2.5)),
    "document": ("#a8d2ff", line("M24 33h17 M24 38h17 M24 43h17 M24 48h11", INK, 2.5)),
    "spreadsheet": ("#8fd8a0", line("M23 33h19v15H23z M23 38h19 M23 43h19 M30 33v15", INK, 2)),
    "presentation": ("#ffc27a", line("M22 33h21v12H22z M32.500 45v4 M28 49h9 M28 41v-2 M32.500 41v-5 M37 41v-3",
                                     INK, 2.5)),
    "pdf": ("#ff9d9d", line("M23 48c6-3 9-10 9-16 0-3 3-2 2 1-1 7 4 11 9 11 3 0 2 3-1 2-6-2-13 0-17 3-2 1-3 0-2-1z",
                            INK, 2)),
    "image": ("#8fdede", line("M23 48l7-10 5 6 3-3 5 7z", INK, 2.5) + f'<circle cx="38" cy="34" r="3" fill="{INK}"/>'),
    "audio": ("#f3a9d6", line("M29 45V34l11-2v11", INK) + solid(
        "M25.500 45a3.500 3 0 1 0 7 0a3.500 3 0 1 0-7 0M36.500 43a3.500 3 0 1 0 7 0a3.500 3 0 1 0-7 0", INK)),
    "video": ("#b7a8ff", solid("M27 32.500l14 8-14 8z", INK)),
    "archive": ("#e6c77e", line("M32.500 28v14", INK, 2) + line("M29 30h3 M33 33h3 M29 36h3 M33 39h3", INK, 2.5)
                + line("M29 43h7v6h-7z", INK, 2.5)),
    "executable": ("#a9b4ff", line("M23 34h19v14H23z M27 38l4 3-4 3 M33 45h5", INK, 2.5)),
    "font": ("#cfc3b8", line("M24 48l8.500-16 8.500 16 M27.500 42h10", INK)),
    "disc": ("#c3cbd8", line("M32.500 31.500a9 9 0 1 0 .1 0z M32.500 39a1.500 1.500 0 1 0 .1 0z", INK, 2.5)),
    "key": ("#f1d779", line("M28 36a5 5 0 1 0 .1 0z M33 41h10 M39 41v5 M43 41v4", INK)),
    "calendar": ("#ffb0b8", line("M23 34h19v15H23z M23 39h19 M28 31v5 M37 31v5", INK, 2.5)),
    "contact": ("#a6d7f5", line("M32.500 33a4 4 0 1 0 .1 0z M24 49c1-10 16-10 17 0", INK, 2.5)),
}

# Nom d'icône générique freedesktop -> famille
GENERIC = {
    "application-x-generic": "generic", "unknown": "generic", "application-octet-stream": "generic",
    "text-x-generic": "text", "text-plain": "text", "text-x-generic-template": "text",
    "text-x-script": "script", "text-html": "html",
    "x-office-document": "document", "x-office-spreadsheet": "spreadsheet",
    "x-office-presentation": "presentation", "x-office-calendar": "calendar",
    "x-office-address-book": "contact",
    "image-x-generic": "image", "audio-x-generic": "audio", "video-x-generic": "video",
    "package-x-generic": "archive", "application-x-executable": "executable",
    "font-x-generic": "font", "media-optical": "disc",
}

# Types que la famille générique de la base MIME classe mal ou pas du tout
EXACT = {
    "application/pdf": "pdf",
    "application/json": "script", "application/xml": "script", "application/toml": "script",
    "application/yaml": "script", "application/x-yaml": "script", "application/sql": "script",
    "text/markdown": "text",
    # La base MIME les range parmi les textes simples
    **{name: "script" for name in (
        "text/x-python", "text/x-python3", "text/x-csrc", "text/x-chdr", "text/x-c++src", "text/x-c++hdr",
        "text/x-java", "text/rust", "text/x-rust", "text/x-go", "text/x-qml", "text/css", "text/javascript",
        "application/javascript", "application/x-shellscript", "application/x-php", "application/x-ruby",
        "application/x-perl", "text/x-lua", "text/x-cmake")},
    "application/x-iso9660-image": "disc", "application/x-cd-image": "disc",
    "application/pgp-keys": "key", "application/pgp-encrypted": "key", "application/pgp-signature": "key",
    "application/pkix-cert": "key", "application/x-x509-ca-cert": "key", "application/pkcs12": "key",
    "application/x-pem-file": "key",
}


def pairs(path):
    if not path.is_file():
        return {}
    return dict(row.split(":", 1) for row in path.read_text(encoding="utf-8").split() if ":" in row)


def family(mime, generic):
    if mime in EXACT:
        return EXACT[mime]
    media = mime.split("/")[0]
    if media in ("image", "audio", "video", "font"):
        return media
    if generic in GENERIC and GENERIC[generic] != "generic":
        return GENERIC[generic]
    if media == "text":
        return "text"
    if any(word in mime for word in ("zip", "compress", "archive", "-tar", "package")):
        return "archive"
    return "generic"


def mime_names():
    """Nom d'icône -> famille, pour tous les types connus du système."""
    names = dict(GENERIC)
    types_file = MIME / "types"
    if not types_file.is_file():
        sys.exit(f"Base MIME introuvable : {types_file}")
    types = types_file.read_text(encoding="utf-8").split()
    generics = pairs(MIME / "generic-icons")
    icons = pairs(MIME / "icons")
    families = {}
    for mime in types:
        if mime.startswith(("inode/", "x-content/")):
            continue
        families[mime] = family(mime, generics.get(mime))
        names.setdefault(mime.replace("/", "-"), families[mime])
        if mime in icons:
            names.setdefault(icons[mime], families[mime])
    for alias, target in (row.split() for row in
                          (MIME / "aliases").read_text(encoding="utf-8").splitlines() if row):
        if target in families:
            names.setdefault(alias.replace("/", "-"), families[target])
    # Les noms propres à Breeze passeraient sinon devant notre thème
    for path in BREEZE.glob("*/*.svg"):
        media, _, subtype = path.stem.partition("-")
        if media in ("application", "text", "image", "audio", "video", "font"):
            mime = f"{media}/{subtype}"
            names.setdefault(path.stem, family(mime, generics.get(mime)))
    return names


# ---------------------------------------------------------------- Symboliques

# Pictogrammes au trait de la maquette, partagés avec NashiKit
GLYPHS = Path(__file__).resolve().parents[3] / "kit" / "icons"

# glyphe de kit/icons -> noms freedesktop (« -symbolic » ajouté en plus)
KIT_SYMBOLS = {
    "shell-wifi": ["network-wireless", "network-wireless-signal-excellent"],
    "shell-wifi-good": ["network-wireless-signal-good"],
    "shell-wifi-ok": ["network-wireless-signal-ok"],
    "shell-wifi-weak": ["network-wireless-signal-weak"],
    "shell-wired": ["network-wired"],
    "settings-bluetooth": ["preferences-system-bluetooth", "preferences-system-bluetooth-activated",
                           "network-bluetooth", "network-bluetooth-activated", "bluetooth"],
    "shell-moon": ["weather-clear-night"],
    "shell-bell": ["notifications", "preferences-desktop-notification"],
    "shell-bell-off": ["notifications-disabled"],
    "shell-sun": ["display-brightness"],
    "shell-mute": ["audio-volume-muted"],
    "shell-volume-low": ["audio-volume-low"],
    "shell-volume-medium": ["audio-volume-medium"],
    "shell-sound": ["audio-volume-high"],
    "shell-battery": ["battery"],
    "shell-battery-charging": ["battery-full-charging"],
    "shell-power": ["system-shutdown"],
    "action-refresh": ["view-refresh"],
    "action-lock": ["system-lock-screen", "object-locked"],
    "action-suspend": ["system-suspend", "media-playback-pause"],
    "action-run": ["system-run", "media-playback-start"],
    "action-logout": ["system-log-out"],
    "action-restart": ["system-reboot"],
    "action-download": ["go-down"],
    "action-open": ["document-open"],
    "action-login": ["preferences-system-login"],
    "action-warning": ["dialog-warning", "messagebox_warning"],
    "settings-desktop": ["user-desktop"],
    "settings-display": ["video-display"],
    "settings-account": ["user-identity"],
    "settings-keyboard": ["input-keyboard", "preferences-desktop-keyboard-shortcut"],
    "settings-accessibility": ["preferences-desktop-accessibility"],
    "device-app": ["application-x-executable"],
    "device-screensaver": ["preferences-desktop-screensaver"],
    "device-headphones": ["audio-headphones"],
    "device-mouse": ["input-mouse"],
    "device-phone": ["phone"],
    "place-home": ["user-home", "go-home"],
    "place-documents": ["folder-documents"],
    "place-download": ["folder-download"],
    "place-music": ["folder-music"],
    "place-pictures": ["folder-pictures"],
    "place-videos": ["folder-videos"],
    "place-trash": ["user-trash"],
    "place-drive": ["drive-harddisk"],
}

# Noms dont la version en couleurs existe ailleurs : « -symbolic » seulement
SYMBOLIC_ONLY = {
    "shell-settings": ["preferences-system"],
    "app-files": ["system-file-manager"],
    "app-terminal": ["utilities-terminal"],
    "place-folder": ["folder"],
}


def symbolic(glyph):
    """Reprend un glyphe en lui faisant suivre la couleur de texte du thème."""
    source = (GLYPHS / f"{glyph}.svg").read_text(encoding="utf-8")
    opening = source.index(">", source.index("<svg")) + 1
    head, body = source[:opening], source[opening:source.rindex("</svg>")]
    attributes = head[head.index("fill="):-1]
    # KDE remplace la feuille « current-color-scheme » selon le thème clair ou sombre
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="16" height="16" viewBox="0 0 24 24">\n'
            '  <style type="text/css" id="current-color-scheme">.ColorScheme-Text { color:#232629; }</style>\n'
            f'  <g class="ColorScheme-Text" {attributes}>{body}</g>\n</svg>\n').replace("#fff", "currentColor")


def write_symbols(directory):
    for mapping, plain in ((KIT_SYMBOLS, True), (SYMBOLIC_ONLY, False)):
        for glyph, names in mapping.items():
            content = symbolic(glyph)
            targets = [f"{name}-symbolic" for name in names] + (names if plain else [])
            # Les dossiers en couleurs gardent leur nom sans suffixe
            targets = [name for name in targets
                       if name not in PLACES and not any(name in aliases for _, aliases in PLACES.values())]
            (directory / f"{targets[0]}.svg").write_text(content, encoding="utf-8")
            for name in targets[1:]:
                link(directory, name, targets[0])


# ---------------------------------------------------------------- Écriture

def link(directory, name, target):
    if name != target:
        (directory / f"{name}.svg").symlink_to(f"{target}.svg")


def generate(root):
    shutil.rmtree(root, ignore_errors=True)
    places, mimetypes = root / "places", root / "mimetypes"
    places.mkdir(parents=True)
    mimetypes.mkdir()
    symbols = root / "symbolic"
    symbols.mkdir()
    write_symbols(symbols)

    for name, (content, aliases) in PLACES.items():
        (places / f"{name}.svg").write_text(content, encoding="utf-8")
        for alias in aliases:
            link(places, alias, name)

    # Le fichier réel de chaque famille porte un nom à part, tous les autres le visent
    for name, (color, symbol) in FILES.items():
        (mimetypes / f"nashi-file-{name}.svg").write_text(page(color, symbol), encoding="utf-8")
    for name, kind in mime_names().items():
        link(mimetypes, name, f"nashi-file-{kind}")

    sections = "".join(
        f"\n[{directory}]\nSize=64\nMinSize=16\nMaxSize=512\nType=Scalable\nContext={context}\n"
        for directory, context in (("places", "Places"), ("mimetypes", "MimeTypes")))
    sections += "\n[symbolic]\nSize=16\nMinSize=8\nMaxSize=512\nType=Scalable\nContext=Actions\n"
    (root / "index.theme").write_text(
        "[Icon Theme]\nName=Nashi\nComment=Dossiers et fichiers aux couleurs de Nashi\n"
        "Inherits=breeze,hicolor\nExample=folder\nDirectories=places,mimetypes,symbolic\n"
        # Sans cette ligne, KDE ne recolore pas les symboliques (ni ceux de Breeze)
        "FollowsColorScheme=true\n"
        "DesktopDefault=48\nToolbarDefault=22\nMainToolbarDefault=22\nSmallDefault=16\n"
        "PanelDefault=48\nDialogDefault=32\n" + sections,
        encoding="utf-8")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    generate(Path(sys.argv[1]).resolve() / "Nashi")
