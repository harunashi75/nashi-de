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
        TitleButtonSize = 28,
        TitleButtonSpacing = 8,
        MaximizeIconSize = 13,
    };
    Q_ENUM(Metric)
};
