#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

// Espace de noms Qt (et non un gadget : QML veut un nom de type valeur en
// minuscule) : WindowMetrics::X en C++, WindowMetrics.X en QML.
namespace WindowMetrics
{
    Q_NAMESPACE
    QML_ELEMENT

    enum Metric {
        CompactWidth = 650,
        ContentMargin = 22,
        CompactContentMargin = 18,
        ContentTopMargin = 6,
        HeaderHeight = 56,
        TitleLeftMargin = 18,
        TitleRightMargin = 15,
        TitleIconSize = 20,
        TitleIconSpacing = 10,
        TitleButtonSize = 24,
        TitleButtonSpacing = 13,
        // Hamburger : bouton plat de libadwaita
        TitleMenuButtonSize = 34,
        TitleMenuButtonRadius = 9,
        TitleGlyphSize = 16,

        // Formes partagées avec le Terminal (maquette 1.3)
        RadiusWindow = 26,
        RadiusMenu = 20,
        RadiusCard = 22,
        RadiusControl = 16,
        RadiusMenuItem = 14,
        ControlHeight = 38,
        // Menus : identiques dans les trois apps
        MenuWidth = 240,
        MenuPadding = 8,
        MenuItemHeight = 34,
        MenuItemRadius = 12,
        MenuSpacing = 0,
        MenuFontSize = 13,
    };
    Q_ENUM_NS(Metric)
}
