#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

struct WindowMetrics
{
    Q_GADGET
    QML_ELEMENT
    QML_UNCREATABLE("Dimensions partagées des fenêtres Nashi")

public:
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
    Q_ENUM(Metric)
};
