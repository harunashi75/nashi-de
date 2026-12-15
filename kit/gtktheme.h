#pragma once

#include <QString>

// Le thème GTK de Nashi (data/themes/gtk) pour les applications GTK et
// Firefox : « Nashi » la nuit, « NashiLight » le jour. Comme kde-gtk-config,
// il passe par les settings.ini de GTK 3 et 4 et par gsettings.
namespace NashiGtkTheme
{
QString themeName(bool dark);

// Le thème que nomme gtk-3.0/settings.ini de configDir, vide s'il n'en nomme pas
QString current(const QString &configDir);

// Nomme le thème dans gtk-3.0 et gtk-4.0 de configDir, sans toucher aux
// autres réglages du fichier. Vrai si quelque chose a changé.
bool apply(const QString &configDir, bool dark);

// gsettings (org.gnome.desktop.interface) : ce que lisent GTK 4 et Firefox
void applyDesktopSettings(bool dark);
}
