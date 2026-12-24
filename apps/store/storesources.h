#pragma once

#include "catalog.h"

#include <QString>

// D'où vient un logiciel, partagé entre les morceaux de Store
namespace StoreSources
{
using namespace Qt::StringLiterals;

inline const QString flathub = u"flathub"_s;
inline const QString arch = u"arch"_s;
inline const QString aurSource = u"aur"_s;
inline const QString aurPrefix = u"aur:"_s;

inline QString sourceLabel(const QString &source)
{
    if (source == flathub)
        return u"Flathub"_s;
    if (source == arch)
        return u"Arch"_s;
    if (source == aurSource)
        return u"AUR"_s;
    return source;
}

inline bool isAur(const StoreApp &app)
{
    return app.id.startsWith(aurPrefix);
}
}
