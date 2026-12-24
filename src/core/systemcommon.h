#pragma once

// Ce que partagent les fichiers de SystemCapabilities (systemcapabilities.cpp,
// systemfiles.cpp, systemapps.cpp, systemspatial.cpp)

#include "actions.h"

#include <KService>

#include <QVariantMap>

namespace Core {

inline ActionResult failure(const QString &message)
{
    return { message, {}, false, true };
}

// Une ligne de réponse de la barre « Demande »
inline QVariantMap row(const QString &glyph, const QString &title, const QString &subtitle,
                       const QString &kind = {}, const QString &value = {}, const QString &ui = {})
{
    using namespace Qt::StringLiterals;
    return { { u"glyph"_s, glyph }, { u"title"_s, title }, { u"subtitle"_s, subtitle },
             { u"kind"_s, kind }, { u"value"_s, value }, { u"ui"_s, ui } };
}

// Les applications installées qui répondent à ce nom (systemapps.cpp)
KService::List matching(const QString &name);

}
