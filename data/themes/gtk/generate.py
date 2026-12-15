#!/usr/bin/env python3
"""Régénère le thème GTK de Nashi (Calme : design/calme/apps.html).

Papier et encre, comme le style Qt (style/nashistyle.cpp) et les schémas de
couleurs : traits fins à la place des ombres, coins de 6, bouton principal
cerclé de lumière, sélection en voile léger. Deux thèmes : « Nashi » (nuit) et
« NashiLight » (jour). Les couleurs sont celles de kit/Theme.qml.
"""

from pathlib import Path

ROOT = Path(__file__).resolve().parent

DARK = dict(
    name="Nashi", dark=True,
    window="#131314", view="#0c0c0d", surface="#1b1b1c", hover="#232324",
    line="#2a2a2b", outline="#3d3d3e", text="#ecebe8", muted="#9d9b95", subtle="#807e79",
    accent="#b7a8ff", ink="#151417", veil="#322f42", danger="#e8928d", warm="#e6b980",
    shade="rgba(255, 255, 255, 0.06)",
)
LIGHT = dict(
    name="NashiLight", dark=False,
    window="#fbfbf9", view="#fbfbf9", surface="#f1f0ec", hover="#e8e6e1",
    line="#dddbd6", outline="#c9c7c1", text="#1c1c1b", muted="#5c5a55", subtle="#6c6a65",
    accent="#6c55d9", ink="#1c1c1b", veil="#e2ddf5", danger="#b84a43", warm="#b8752a",
    shade="rgba(0, 0, 0, 0.05)",
)


def colors(t):
    # Les noms de GTK 3, ceux de libadwaita (GTK 4) et ceux de Breeze/Adwaita
    names = {
        "theme_bg_color": t["window"], "theme_fg_color": t["text"],
        "theme_base_color": t["view"], "theme_text_color": t["text"],
        "theme_selected_bg_color": t["veil"], "theme_selected_fg_color": t["text"],
        "theme_unfocused_bg_color": t["window"], "theme_unfocused_fg_color": t["muted"],
        "theme_unfocused_base_color": t["view"], "theme_unfocused_text_color": t["muted"],
        "theme_unfocused_selected_bg_color": t["veil"], "theme_unfocused_selected_fg_color": t["text"],
        "insensitive_bg_color": t["window"], "insensitive_fg_color": t["subtle"],
        "insensitive_base_color": t["view"], "theme_hovering_selected_bg_color": t["veil"],
        "borders": t["line"], "unfocused_borders": t["line"],
        "warning_color": t["warm"], "error_color": t["danger"], "success_color": t["accent"],
        "link_color": t["accent"], "visited_link_color": t["accent"],
        "content_view_bg": t["view"],
        "accent_color": t["accent"], "accent_bg_color": t["veil"], "accent_fg_color": t["text"],
        "destructive_color": t["danger"], "destructive_bg_color": t["danger"], "destructive_fg_color": t["ink"],
        "window_bg_color": t["window"], "window_fg_color": t["text"],
        "view_bg_color": t["view"], "view_fg_color": t["text"],
        "headerbar_bg_color": t["window"], "headerbar_fg_color": t["muted"],
        "headerbar_border_color": t["line"], "headerbar_backdrop_color": t["window"],
        "headerbar_shade_color": "transparent", "headerbar_darker_shade_color": "transparent",
        "card_bg_color": t["surface"], "card_fg_color": t["text"], "card_shade_color": "transparent",
        "dialog_bg_color": t["window"], "dialog_fg_color": t["text"],
        "popover_bg_color": t["window"], "popover_fg_color": t["text"], "popover_shade_color": "transparent",
        "sidebar_bg_color": t["window"], "sidebar_fg_color": t["text"],
        "sidebar_backdrop_color": t["window"], "sidebar_shade_color": "transparent",
        "secondary_sidebar_bg_color": t["window"], "secondary_sidebar_fg_color": t["text"],
        "secondary_sidebar_backdrop_color": t["window"], "secondary_sidebar_shade_color": "transparent",
        "thumbnail_bg_color": t["surface"], "thumbnail_fg_color": t["text"],
        "shade_color": "transparent", "scrollbar_outline_color": "transparent",
    }
    return "".join(f"@define-color {k} {v};\n" for k, v in names.items())


def sheet(t, gtk4):
    popover = "popover.background > contents, popover.menu > contents" if gtk4 else "menu, .menu, .popup, popover.background"
    check = "check, radio" if gtk4 else "check, radio"
    return f"""
/* Nashi, Calme : papier et encre. Généré par data/themes/gtk/generate.py */

* {{
  outline-color: alpha({t["accent"]}, 0.55);
  outline-style: solid;
  outline-width: 0;
  outline-offset: -2px;
  -gtk-icon-style: symbolic;
  box-shadow: none;
  text-shadow: none;
  -gtk-icon-shadow: none;
}}

*:focus-visible {{ outline-width: 1px; }}

window, .background, dialog, messagedialog {{
  background-color: @theme_bg_color;
  color: @theme_fg_color;
}}

window.csd, window.csd decoration, decoration {{
  border-radius: 10px;
  box-shadow: 0 0 0 1px {t["line"]};
  margin: 0;
}}

label {{ color: inherit; }}
label.dim-label, .dim-label, label.subtitle, .caption {{ color: {t["muted"]}; }}
label:disabled, *:disabled {{ color: @insensitive_fg_color; }}
selection, *:selected, label selection {{ background-color: @theme_selected_bg_color; color: @theme_selected_fg_color; }}
separator, .sidebar separator {{ background-color: {t["line"]}; min-width: 1px; min-height: 1px; }}

/* Barre de titre : fine, fondue dans la fenêtre */
headerbar, .titlebar {{
  background: @theme_bg_color;
  color: {t["muted"]};
  border: none;
  border-bottom: 1px solid {t["line"]};
  box-shadow: none;
  min-height: 36px;
  padding: 0 6px;
}}
headerbar:backdrop, .titlebar:backdrop {{ color: {t["subtle"]}; }}
headerbar .title, .titlebar .title {{ font-weight: normal; color: {t["muted"]}; }}
headerbar .subtitle {{ color: {t["subtle"]}; }}
windowcontrols button, headerbar button.titlebutton, .titlebutton {{
  min-width: 22px; min-height: 22px; padding: 0; margin: 0 2px;
  background: transparent; border: none; color: {t["subtle"]};
}}
windowcontrols button:hover, headerbar button.titlebutton:hover {{ color: @theme_fg_color; background: transparent; }}

/* Boutons : un trait, pas d'aplat */
button, .button {{
  background-image: none;
  background-color: {t["surface"]};
  color: @theme_fg_color;
  border: 1px solid {t["line"]};
  border-radius: 6px;
  padding: 4px 12px;
  min-height: 24px;
  min-width: 16px;
  transition: none;
}}
button:hover {{ background-color: {t["hover"]}; border-color: {t["outline"]}; }}
button:active, button:checked {{ background-color: @theme_selected_bg_color; border-color: {t["outline"]}; color: @theme_fg_color; }}
button:disabled {{ color: @insensitive_fg_color; background-color: transparent; }}
button.flat, button.image-button.flat, toolbar button, .toolbar button, headerbar button {{
  background-color: transparent; border-color: transparent;
}}
button.flat:hover, toolbar button:hover, headerbar button:hover {{ background-color: {t["shade"]}; }}
button.flat:checked, toolbar button:checked, headerbar button:checked {{ background-color: @theme_selected_bg_color; }}
button.suggested-action, button.default, button.text-button.suggested-action {{
  background-color: transparent; color: @theme_fg_color; border: 1px solid {t["accent"]};
}}
button.suggested-action:hover, button.default:hover {{ background-color: alpha({t["accent"]}, 0.14); }}
button.destructive-action {{ background-color: transparent; color: {t["danger"]}; border: 1px solid alpha({t["danger"]}, 0.6); }}
button.destructive-action:hover {{ background-color: alpha({t["danger"]}, 0.12); }}
button.circular, button.pill {{ border-radius: 6px; }}
.linked > button {{ border-radius: 0; }}
.linked > button:first-child {{ border-radius: 6px 0 0 6px; }}
.linked > button:last-child {{ border-radius: 0 6px 6px 0; }}
.linked > button:only-child {{ border-radius: 6px; }}

/* Champs */
entry, spinbutton, .entry, textview text, searchbar entry {{
  background-color: {t["view"]};
  color: @theme_text_color;
  border: 1px solid {t["line"]};
  border-radius: 6px;
  padding: 3px 8px;
  min-height: 24px;
  caret-color: {t["accent"]};
}}
entry:focus, spinbutton:focus-within {{ border-color: alpha({t["accent"]}, 0.8); }}
entry:disabled {{ color: @insensitive_fg_color; }}
entry selection, textview selection, text selection {{ background-color: @theme_selected_bg_color; color: @theme_selected_fg_color; }}
entry placeholder, entry .placeholder {{ color: {t["subtle"]}; }}
spinbutton button {{ border-radius: 0; border: none; background: transparent; }}
textview, textview text {{ background-color: {t["view"]}; color: @theme_text_color; }}

combobox button.combo, dropdown > button, dropdown button.toggle {{ padding: 2px 10px; }}
combobox arrow, dropdown arrow {{ color: {t["muted"]}; }}

/* Cases, boutons radio, interrupteurs */
{check} {{
  background-color: {t["view"]};
  border: 1px solid {t["outline"]};
  color: {t["ink"]};
  min-width: 14px; min-height: 14px;
  margin: 2px;
  box-shadow: none;
  -gtk-icon-source: none;
}}
check {{ border-radius: 3px; }}
radio {{ border-radius: 9999px; }}
check:hover, radio:hover {{ border-color: {t["accent"]}; }}
check:checked, radio:checked, check:indeterminate {{
  background-color: {t["accent"]};
  border-color: {t["accent"]};
  -gtk-icon-source: -gtk-icontheme("object-select-symbolic");
}}
radio:checked {{ -gtk-icon-source: -gtk-icontheme("media-record-symbolic"); }}
check:disabled, radio:disabled {{ background-color: transparent; border-color: {t["line"]}; }}
switch {{
  background-color: {t["surface"]}; border: 1px solid {t["outline"]}; border-radius: 9999px;
  min-width: 36px; min-height: 18px; color: transparent;
}}
switch slider {{
  background-color: {t["muted"]}; border: none; border-radius: 9999px;
  min-width: 14px; min-height: 14px; margin: 1px;
}}
switch:checked {{ background-color: alpha({t["accent"]}, 0.30); border-color: {t["accent"]}; }}
switch:checked slider {{ background-color: {t["accent"]}; }}

/* Curseurs et progression : un trait fin */
scale trough, progressbar trough {{
  background-color: {t["line"]}; border: none; border-radius: 9999px; min-height: 2px; min-width: 2px;
}}
scale highlight, progressbar progress {{
  background-color: @theme_fg_color; border: none; border-radius: 9999px; min-height: 2px; min-width: 2px;
}}
scale slider {{
  background-color: @theme_fg_color; border: none; border-radius: 9999px;
  min-width: 12px; min-height: 12px; margin: -5px;
}}
scale slider:hover {{ background-color: {t["accent"]}; }}
progressbar {{ color: {t["muted"]}; font-size: 0.85em; }}
levelbar block.filled {{ background-color: @theme_fg_color; border: none; }}
levelbar block.empty {{ background-color: {t["line"]}; border: none; }}

/* Barres de défilement : fines, qui s'effacent */
scrollbar {{ background: transparent; border: none; }}
scrollbar slider {{
  background-color: alpha({t["muted"]}, 0.45); border-radius: 9999px; border: none;
  min-width: 5px; min-height: 5px; margin: 2px;
}}
scrollbar slider:hover {{ background-color: alpha({t["muted"]}, 0.75); }}
scrollbar button {{ min-width: 0; min-height: 0; padding: 0; background: none; border: none; opacity: 0; }}
scrollbar trough {{ background: transparent; border: none; }}
scrollbar.overlay-indicator:not(.hovering) slider {{ min-width: 3px; min-height: 3px; }}

/* Listes et arbres : une ligne, un voile quand on la choisit */
list, listview, columnview, treeview.view, iconview, .view, .content-view, .sidebar {{
  background-color: {t["view"]};
  color: @theme_text_color;
}}
.sidebar, placessidebar, list.navigation-sidebar {{ background-color: @theme_bg_color; border: none; }}
row, listview > row {{
  background-color: transparent; border-radius: 6px; padding: 2px 4px;
}}
row:hover, treeview.view:hover {{ background-color: {t["shade"]}; }}
row:selected, row:selected:hover, treeview.view:selected, treeview.view:selected:hover,
iconview:selected, .view:selected, listview > row:selected, columnview > listview > row:selected {{
  background-color: @theme_selected_bg_color; color: @theme_selected_fg_color;
}}
treeview.view {{ border-radius: 0; }}
treeview.view:selected {{ border-radius: 0; }}
treeview.view header button, columnview > header > button, treeview header button {{
  background: transparent; border: none; border-bottom: 1px solid {t["line"]}; border-radius: 0;
  color: {t["muted"]}; font-weight: normal; padding: 4px 8px;
}}
treeview.view.separator {{ color: {t["line"]}; }}
treeview.view:hover {{ border-radius: 0; }}

/* Onglets : des mots, un trait sous celui qu'on lit */
notebook > header {{ background: transparent; border: none; box-shadow: none; }}
notebook > header > tabs > tab {{
  background: transparent; border: none; border-radius: 0; color: {t["muted"]};
  padding: 4px 12px; min-height: 24px; box-shadow: none;
}}
notebook > header > tabs > tab:hover {{ color: @theme_fg_color; }}
notebook > header > tabs > tab:checked {{ color: @theme_fg_color; box-shadow: inset 0 -1px {t["accent"]}; }}
notebook > header.top {{ border-bottom: 1px solid {t["line"]}; }}
notebook > stack, notebook {{ background-color: transparent; border: none; }}

/* Menus, bulles : papier, un trait, pas d'ombre, des mots */
{popover} {{
  background-color: {t["window"]};
  color: @theme_fg_color;
  border: 1px solid {t["outline"]};
  border-radius: 8px;
  padding: 4px;
  box-shadow: none;
}}
menu, .menu, popover.menu contents {{ padding: 4px; }}
menuitem, modelbutton, popover.menu modelbutton {{
  background: transparent; border: none; border-radius: 4px; padding: 4px 10px; min-height: 22px; color: @theme_fg_color;
}}
menuitem:hover, modelbutton:hover, popover.menu modelbutton:hover {{ background-color: {t["shade"]}; }}
menuitem:disabled, modelbutton:disabled {{ color: @insensitive_fg_color; }}
menuitem separator, menu separator, popover separator {{ background-color: transparent; min-height: 6px; }}
menubar, .menubar {{ background-color: @theme_bg_color; color: {t["muted"]}; border: none; box-shadow: none; }}
menubar > menuitem {{ padding: 4px 10px; }}
menubar > menuitem:hover {{ color: @theme_fg_color; background: transparent; }}
menuitem arrow, menuitem check, menuitem radio {{ color: {t["muted"]}; }}

tooltip, tooltip.background {{
  background-color: {t["window"]}; color: @theme_fg_color; border: 1px solid {t["outline"]}; border-radius: 6px; box-shadow: none;
}}
tooltip label {{ color: @theme_fg_color; }}

/* Barres d'outils, d'état, cadres */
toolbar, .toolbar, actionbar, searchbar, statusbar {{
  background-color: @theme_bg_color; border: none; color: {t["muted"]};
}}
searchbar {{ border-bottom: 1px solid {t["line"]}; }}
actionbar {{ border-top: 1px solid {t["line"]}; }}
frame > border, .frame {{ border: 1px solid {t["line"]}; border-radius: 8px; }}
scrolledwindow viewport, scrolledwindow {{ border-color: {t["line"]}; }}
paned > separator {{ background-color: {t["line"]}; min-width: 1px; min-height: 1px; }}
expander arrow {{ color: {t["muted"]}; }}

/* Messages */
infobar {{ background-color: {t["surface"]}; border: 1px solid {t["line"]}; border-radius: 8px; color: @theme_fg_color; }}
infobar.error {{ border-color: alpha({t["danger"]}, 0.6); }}
infobar.warning {{ border-color: alpha({t["warm"]}, 0.6); }}
.error, label.error {{ color: {t["danger"]}; }}
.warning {{ color: {t["warm"]}; }}
.success {{ color: {t["accent"]}; }}
.card, .boxed-list, list.boxed-list {{ background-color: {t["surface"]}; border: 1px solid {t["line"]}; border-radius: 8px; box-shadow: none; }}
"""


def write(t):
    for version, gtk4 in (("gtk-3.0", False), ("gtk-4.0", True)):
        folder = ROOT / t["name"] / version
        folder.mkdir(parents=True, exist_ok=True)
        (folder / "gtk.css").write_text(colors(t) + sheet(t, gtk4))
    (ROOT / t["name"] / "index.theme").write_text(
        f"[Desktop Entry]\nType=X-GNOME-Metatheme\nName={t['name']}\nComment=Nashi, Calme : papier et encre\n"
        f"Encoding=UTF-8\n\n[X-GNOME-Metatheme]\nGtkTheme={t['name']}\nMetacityTheme={t['name']}\nIconTheme=Nashi\n"
        "ButtonLayout=:minimize,maximize,close\n")


for theme in (DARK, LIGHT):
    write(theme)
