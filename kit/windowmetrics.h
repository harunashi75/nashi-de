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
        HeaderHeight = 42,
        TitleLeftMargin = 18,
        TitleRightMargin = 15,
        TitleIconSize = 20,
        TitleIconSpacing = 10,
        TitleButtonSize = 24,
        TitleButtonSpacing = 13,
        // Hamburger : bouton plat de libadwaita
        TitleMenuButtonSize = 34,
        TitleMenuButtonRadius = 4,
        TitleGlyphSize = 16,

        // Formes partagées avec le Terminal (maquette 1.3)
        RadiusWindow = 10,
        RadiusMenu = 8,
        RadiusCard = 8,
        RadiusControl = 6,
        RadiusMenuItem = 4,
        ControlHeight = 38,
        // Menus : identiques dans les trois apps
        MenuWidth = 200,
        MenuPadding = 10,
        MenuItemHeight = 30,
        MenuItemRadius = 4,
        MenuSpacing = 0,
        MenuFontSize = 14,
    };
    Q_ENUM_NS(Metric)
}
