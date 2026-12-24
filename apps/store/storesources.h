#pragma once

#include "catalog.h"

#include <QCoreApplication>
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
        // « Arch » seul se confondrait avec l'AUR
        return QCoreApplication::translate("StoreSources", "Arch officiel");
    if (source == aurSource)
        return u"AUR"_s;
    return source;
}

// Ce que la source change pour la personne, à lire avant de choisir
inline QString sourceAbout(const QString &source, const QString &repo)
{
    if (source == flathub)
        return QCoreApplication::translate("StoreSources", "isolé du reste du système");
    if (source != arch)
        return {};
    return repo.isEmpty()
        ? QCoreApplication::translate("StoreSources", "dépôts d’Arch, pas l’AUR ; accès à tout le système, demande ton mot de passe")
        : QCoreApplication::translate("StoreSources", "dépôt « %1 » d’Arch, pas l’AUR ; accès à tout le système, demande ton mot de passe").arg(repo);
}

// La source prise d'office : Flathub si l'éditeur y est vérifié, sinon les
// dépôts d'Arch, signés ; Flathub non vérifié seulement faute de mieux
inline QString preferredSource(bool onFlathub, bool verified, bool inArch, bool archFirst)
{
    if (inArch && (!onFlathub || !verified || archFirst))
        return arch;
    return onFlathub ? flathub : QString();
}

inline bool isAur(const StoreApp &app)
{
    return app.id.startsWith(aurPrefix);
}
}
