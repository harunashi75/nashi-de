#!/usr/bin/env python3
"""Génère le thème d'icônes Nashi (dossiers, types de fichiers, symboliques).

Usage : generate.py <dossier de sortie>

Les noms couverts viennent de la base MIME du système : chaque type connu
devient un lien vers l'icône de sa famille. Les actions courantes sont
dessinées ici ; le reste vient de Breeze s'il est installé, sinon d'Adwaita
puis de hicolor.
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
    "shell-offline": ["network-offline"],
    "shell-clipboard": ["edit-paste"],
    "action-logout": ["system-log-out", "application-exit"],
    "action-refresh": ["view-refresh"],
    "action-lock": ["system-lock-screen", "object-locked"],
    "action-suspend": ["system-suspend", "media-playback-pause"],
    "action-run": ["system-run", "media-playback-start"],
    "action-restart": ["system-reboot"],
    "action-download": ["download"],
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
    "place-pictures": ["folder-pictures", "insert-image"],
    "place-videos": ["folder-videos"],
    "place-trash": ["user-trash"],
    "place-drive": ["drive-harddisk"],
    "settings-printers": ["document-print", "document-print-preview", "printer"],
    "shell-settings": ["configure", "settings-configure", "preferences-other"],
}

# Noms dont la version en couleurs existe ailleurs : « -symbolic » seulement
SYMBOLIC_ONLY = {
    "shell-settings": ["preferences-system"],
    "app-files": ["system-file-manager"],
    "app-terminal": ["utilities-terminal"],
    "place-folder": ["folder"],
}


# Actions courantes des applications KDE et GTK, dessinées au même trait
# que kit/icons (24 × 24, trait de 1,8, bouts arrondis). Chaque entrée :
# éléments SVG, puis noms freedesktop (« -symbolic » ajouté en plus).
DOC = "M7 3h6.5L19 8.5V19a2 2 0 0 1-2 2H7a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2z M13 3v6h6"
FOLDER = "M3 7.5A2.5 2.5 0 0 1 5.5 5h3l2.5 2.5h7.5A2.5 2.5 0 0 1 21 10v7.5a2.5 2.5 0 0 1-2.5 2.5h-13A2.5 2.5 0 0 1 3 17.5z"
LENS = '<circle cx="10.5" cy="10.5" r="6.5"/><path d="M20 20l-4.8-4.8"/>'
CIRCLE = '<circle cx="12" cy="12" r="9"/>'
TRAY = "M4 15v3a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2v-3"
EYE = "M2.5 12S6 5.5 12 5.5 21.5 12 21.5 12 18 18.5 12 18.5 2.5 12 2.5 12z"


def p(*paths):
    return [f'<path d="{d}"/>' for d in paths]


ACTIONS = [
    # Documents
    (p(DOC, "M12 12v6 M9 15h6"), ["document-new", "tab-new", "window-new"]),
    (p("M6 3h10l4 4v12a2 2 0 0 1-2 2H6a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2z", "M8 3v5h7V3", "M8 21v-6h8v6"),
     ["document-save", "document-save-as", "document-save-all"]),
    (p(DOC, "M9 13h6 M9 17h4"), ["document-properties", "document-preview", "text-x-generic-template"]),
    (p("M12 15V3.5 M7.5 8 12 3.5 16.5 8", TRAY), ["document-export", "document-send", "document-share", "upload"]),
    (p("M12 3.5V15 M7.5 10.5 12 15l4.5-4.5", TRAY), ["document-import"]),
    (p("M9 14 4 9l5-5", "M4 9h10.5a5.5 5.5 0 0 1 0 11H11"), ["edit-undo", "document-revert"]),
    (p("M15 14l5-5-5-5", "M20 9H9.5a5.5 5.5 0 0 0 0 11H13"), ["edit-redo"]),
    (['<rect x="8.5" y="8.5" width="12" height="12" rx="2.5"/>']
     + p("M15.5 8.5V6a2.5 2.5 0 0 0-2.5-2.5H6A2.5 2.5 0 0 0 3.5 6v7A2.5 2.5 0 0 0 6 15.5h2.5"),
     ["edit-copy", "edit-duplicate"]),
    (['<circle cx="6.5" cy="6.5" r="3"/>', '<circle cx="6.5" cy="17.5" r="3"/>']
     + p("M20 4 9 15 M14.5 14.5 20 20 M9 9l3 3"), ["edit-cut"]),
    (p("M4 6.5h16 M10 11v6 M14 11v6", "M5.5 6.5l1 12.5a2 2 0 0 0 2 2h7a2 2 0 0 0 2-2l1-12.5",
       "M9 6.5V4.5a1 1 0 0 1 1-1h4a1 1 0 0 1 1 1v2"), ["edit-delete", "delete", "edit-delete-shred"]),
    ([LENS], ["edit-find", "system-search", "search", "find-location"]),
    (p("M9 5h10a2 2 0 0 1 2 2v10a2 2 0 0 1-2 2H9l-6-7z", "M12.5 9.5l5 5 M17.5 9.5l-5 5"),
     ["edit-clear", "edit-clear-locationbar-rtl", "edit-clear-locationbar-ltr"]),
    (p("M9 5H6a2 2 0 0 0-2 2v10a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V7a2 2 0 0 0-2-2h-3", "M8 12l3 3 5-6"),
     ["edit-select-all"]),
    (p("M15.5 4.5a2.1 2.1 0 0 1 3 3L8 18l-4 1 1-4z", "M13.5 6.5l3 3"),
     ["edit-rename", "document-edit", "edit-entry", "editor", "draw-freehand"]),
    (p("M12 5v14 M5 12h14"), ["list-add", "add", "value-increase"]),
    (p("M5 12h14"), ["list-remove", "remove", "value-decrease"]),
    (p(FOLDER, "M12 10.5v6 M9 13.5h6"), ["folder-new"]),
    (p("M6.5 3.5h11v17l-5.5-4-5.5 4z"), ["bookmark-new", "bookmarks", "bookmark-add-folder", "bookmarks-organize"]),
    (p("M12 3l2.7 5.6 6.1.9-4.4 4.3 1 6.1L12 17l-5.4 2.9 1-6.1-4.4-4.3 6.1-.9z"),
     ["emblem-favorite", "starred", "rating", "favorite"]),
    (p("M10 13.5a4.5 4.5 0 0 0 6.8.5l2.7-2.7a4.5 4.5 0 0 0-6.4-6.4L11.6 6.4",
       "M14 10.5a4.5 4.5 0 0 0-6.8-.5l-2.7 2.7a4.5 4.5 0 0 0 6.4 6.4l1.5-1.5"),
     ["insert-link", "edit-link", "link"]),
    # Navigation
    (p("M19 12H5 M11 6l-6 6 6 6"), ["go-previous", "go-back", "draw-arrow-back"]),
    (p("M5 12h14 M13 6l6 6-6 6"), ["go-next", "go-forward", "draw-arrow-forward"]),
    (p("M12 19V5 M6 11l6-6 6 6"), ["go-up", "go-parent-folder"]),
    (p("M12 5v14 M6 13l6 6 6-6"), ["go-down"]),
    (p("M17 18l-6-6 6-6 M7 6v12"), ["go-first", "media-skip-backward"]),
    (p("M7 6l6 6-6 6 M17 6v12"), ["go-last", "media-skip-forward"]),
    (p("M6 18l6-6 6 6 M6 6h12"), ["go-top"]),
    (p("M6 6l6 6 6-6 M6 18h12"), ["go-bottom"]),
    (p("M15 6l-6 6 6 6"), ["arrow-left", "pan-start", "go-previous-view"]),
    (p("M9 6l6 6-6 6"), ["arrow-right", "pan-end", "go-next-view"]),
    (p("M6 15l6-6 6 6"), ["arrow-up", "pan-up"]),
    (p("M6 9l6 6 6-6"), ["arrow-down", "pan-down"]),
    # Vues
    (p("M9 6h11 M9 12h11 M9 18h11 M4 6h.01 M4 12h.01 M4 18h.01"),
     ["view-list-details", "view-list-text", "format-list-unordered"]),
    (['<rect x="4" y="4" width="6.5" height="6.5" rx="1.5"/>', '<rect x="13.5" y="4" width="6.5" height="6.5" rx="1.5"/>',
      '<rect x="4" y="13.5" width="6.5" height="6.5" rx="1.5"/>', '<rect x="13.5" y="13.5" width="6.5" height="6.5" rx="1.5"/>'],
     ["view-list-icons", "view-grid", "view-app-grid"]),
    (p("M4 6h16 M7 12h10 M10 18h4"), ["view-filter", "view-sort", "view-sort-descending"]),
    (p("M10 6h4 M7 12h10 M4 18h16"), ["view-sort-ascending"]),
    (p("M4 9V5.5A1.5 1.5 0 0 1 5.5 4H9 M15 4h3.5A1.5 1.5 0 0 1 20 5.5V9 M20 15v3.5a1.5 1.5 0 0 1-1.5 1.5H15 M9 20H5.5A1.5 1.5 0 0 1 4 18.5V15"),
     ["view-fullscreen", "zoom-fit-best", "zoom-fit-page"]),
    (p("M9 4v3.5A1.5 1.5 0 0 1 7.5 9H4 M20 9h-3.5A1.5 1.5 0 0 1 15 7.5V4 M15 20v-3.5a1.5 1.5 0 0 1 1.5-1.5H20 M4 15h3.5A1.5 1.5 0 0 1 9 16.5V20"),
     ["view-restore", "view-fullscreen-exit"]),
    ([f'<path d="{EYE}"/>', '<circle cx="12" cy="12" r="3"/>'], ["view-visible", "visibility", "view-preview"]),
    ([f'<path d="{EYE}"/>', '<circle cx="12" cy="12" r="3"/>'] + p("M4 4l16 16"), ["view-hidden", "hint"]),
    (['<rect x="3" y="4" width="18" height="16" rx="2.5"/>'] + p("M9 4v16"), ["sidebar-show", "view-split-left-right"]),
    (['<rect x="3" y="4" width="18" height="16" rx="2.5"/>'] + p("M3 12h18"), ["view-split-top-bottom"]),
    ([LENS] + p("M10.5 7.5v6 M7.5 10.5h6"), ["zoom-in"]),
    ([LENS] + p("M7.5 10.5h6"), ["zoom-out"]),
    ([LENS] + p("M10.5 10.5h.01"), ["zoom-original", "zoom-select"]),
    (p("M4 6h16 M4 12h16 M4 18h16"), ["application-menu", "open-menu", "show-menu"]),
    (p("M5 12h.01 M12 12h.01 M19 12h.01"), ["overflow-menu", "view-more", "view-more-horizontal"]),
    ([CIRCLE] + p("M12 7v5l3 2"), ["view-history", "document-open-recent", "clock", "chronometer", "player-time"]),
    (['<rect x="3.5" y="5" width="17" height="15.5" rx="2.5"/>'] + p("M3.5 10h17 M8 3v4 M16 3v4"),
     ["view-calendar", "view-calendar-day", "office-calendar-symbolic-only"]),
    # Fenêtres et onglets
    (p("M6 6l12 12 M18 6 6 18"), ["tab-close", "document-close", "dialog-close", "edit-delete-remove", "window-close-symbolic-only"]),
    (p("M12 16.5V21 M8.5 3.5h7l-1 5.5 3 3h-11l3-3z"), ["window-pin", "pin"]),
    # Dialogues
    ([CIRCLE] + p("M12 16v-4.5 M12 8h.01"), ["dialog-information", "help-about", "documentinfo", "help-hint", "messagebox_info"]),
    ([CIRCLE] + p("M9.5 9.2a2.6 2.6 0 1 1 3.6 2.4c-.7.3-1.1.9-1.1 1.6v.6 M12 17h.01"),
     ["dialog-question", "help-contents", "help-browser", "help-faq", "system-help"]),
    ([CIRCLE] + p("M9 9l6 6 M15 9l-6 6"), ["dialog-error", "error", "messagebox_critical"]),
    (p("M5 12.5l4.5 4.5L19 7"), ["dialog-ok", "dialog-ok-apply", "object-select", "checkmark", "answer-correct"]),
    ([CIRCLE] + p("M5.6 5.6l12.8 12.8"), ["dialog-cancel", "process-stop", "action-unavailable", "edit-none"]),
    (['<rect x="5" y="11" width="14" height="10" rx="2.5"/>'] + p("M8 11V7.5a4 4 0 0 1 7.7-1.5"), ["object-unlocked"]),
    # Courrier
    (['<rect x="3" y="5" width="18" height="14" rx="2.5"/>'] + p("M3.5 7l8.5 6 8.5-6"),
     ["mail-message-new", "mail-unread", "mail-message", "mail-read", "internet-mail-symbolic-only"]),
    (p("M21 3 10 14 M21 3l-6.5 18-4.5-7-7-4.5z"), ["mail-send", "document-send-symbolic-only", "mail-reply-sender-symbolic-only"]),
    (p("M10 8 5 13l5 5", "M5 13h9a5 5 0 0 0 5-5V6"), ["mail-reply-sender", "mail-reply-all", "mail-forward-symbolic-only"]),
    # Lecture
    (['<rect x="6" y="6" width="12" height="12" rx="2"/>'], ["media-playback-stop"]),
    (p("M11 7v10l-7-5z M20 7v10l-7-5z"), ["media-seek-backward"]),
    (p("M4 7v10l7-5z M13 7v10l7-5z"), ["media-seek-forward"]),
    (['<circle cx="12" cy="12" r="6" fill="currentColor"/>'], ["media-record"]),
    (p("M17 2.5l3 3-3 3 M4 11.5v-1a5 5 0 0 1 5-5h11 M7 21.5l-3-3 3-3 M20 12.5v1a5 5 0 0 1-5 5H4"),
     ["media-playlist-repeat", "media-repeat-all"]),
    (p("M16.5 3.5 20 7l-3.5 3.5 M4 17h3.5c2.5 0 4-1.5 5-3.5l1-3c1-2 2.5-3.5 5-3.5H20",
       "M16.5 13.5 20 17l-3.5 3.5 M4 7h3.5c1.2 0 2.2.4 3 1 M20 17h-1.5c-1.2 0-2.2-.4-3-1"),
     ["media-playlist-shuffle", "media-random-tracks-amarok"]),
    # Texte
    (p("M7 4.5h6a3.75 3.75 0 0 1 0 7.5H7z M7 12h7a3.75 3.75 0 0 1 0 7.5H7z"), ["format-text-bold"]),
    (p("M10 4.5h8 M6 19.5h8 M14 4.5 10 19.5"), ["format-text-italic"]),
    (p("M7 4v7a5 5 0 0 0 10 0V4 M5 20h14"), ["format-text-underline"]),
    (p("M16 4H9.5a3 3 0 0 0 0 6H14.5a3.5 3.5 0 0 1 0 7H7 M4 12h16"), ["format-text-strikethrough"]),
    (p("M4 6h16 M4 10h10 M4 14h16 M4 18h10"), ["format-justify-left", "format-align-paragraph-left"]),
    (p("M4 6h16 M7 10h10 M4 14h16 M7 18h10"), ["format-justify-center"]),
    (p("M4 6h16 M10 10h10 M4 14h16 M10 18h10"), ["format-justify-right"]),
    (p("M4 6h16 M4 10h16 M4 14h16 M4 18h16"), ["format-justify-fill"]),
    (p("M10 6h10 M10 12h10 M10 18h10 M4 5l1.5-1v4.5 M3.8 14.5a1.6 1.6 0 1 1 2.6 1.3L3.8 18.5h3"),
     ["format-list-ordered"]),
    # Images
    (p("M3.5 12a8.5 8.5 0 1 0 2.5-6L3.5 8.5", "M3.5 3.5v5h5"), ["object-rotate-left", "rotation-allowed"]),
    (p("M20.5 12a8.5 8.5 0 1 1-2.5-6l2.5 2.5", "M20.5 3.5v5h-5"), ["object-rotate-right"]),
    (p("M6.5 2.5v13a2 2 0 0 0 2 2h13 M17.5 21.5v-13a2 2 0 0 0-2-2h-13"), ["transform-crop", "image-crop"]),
    (p("M12 3v18 M8 7 3.5 17H8z M16 7l4.5 10H16z"), ["object-flip-horizontal"]),
    (p("M3 12h18 M7 8 17 3.5V8z M7 16l10 4.5V16z"), ["object-flip-vertical"]),
]


def drawn(elements):
    """Glyphe dessiné ici, qui suit la couleur de texte du thème comme les autres."""
    body = "".join(elements)
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="16" height="16" viewBox="0 0 24 24">\n'
            '  <style type="text/css" id="current-color-scheme">.ColorScheme-Text { color:#232629; }</style>\n'
            '  <g class="ColorScheme-Text" fill="none" stroke="currentColor" stroke-width="1.8"'
            f' stroke-linecap="round" stroke-linejoin="round">{body}</g>\n</svg>\n')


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
    # Les glyphes de NashiKit passent devant : un nom déjà écrit est gardé
    for elements, names in ACTIONS:
        targets = []
        for name in names:
            if name.endswith("-symbolic-only"):
                targets.append(name.removesuffix("-only"))
            else:
                targets += [f"{name}-symbolic", name]
        targets = [name for name in targets if not (directory / f"{name}.svg").exists()]
        if not targets:
            continue
        (directory / f"{targets[0]}.svg").write_text(drawn(elements), encoding="utf-8")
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
        "Inherits=breeze,Adwaita,hicolor\nExample=folder\nDirectories=places,mimetypes,symbolic\n"
        # Sans cette ligne, KDE ne recolore pas les symboliques (ni ceux de Breeze)
        "FollowsColorScheme=true\n"
        "DesktopDefault=48\nToolbarDefault=22\nMainToolbarDefault=22\nSmallDefault=16\n"
        "PanelDefault=48\nDialogDefault=32\n" + sections,
        encoding="utf-8")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    generate(Path(sys.argv[1]).resolve() / "Nashi")
