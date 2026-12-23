#pragma once

#include "nashicore.h"

#include <QCoreApplication>
#include <QUrl>
#include <QVariantList>

#include <functional>

namespace Core {

// Le Web comme capacité du système : ouvrir un site ou une recherche dans le
// navigateur par défaut (Firefox sur Nashi OS)
class WebCapabilities
{
    Q_DECLARE_TR_FUNCTIONS(WebCapabilities)

public:
    // Ouvre l'adresse ; absent : xdg-open. Les tests le remplacent
    using Opener = std::function<void(const QUrl &url)>;

    explicit WebCapabilities(const Opener &opener = {});

    void registerIn(NashiCore &core);

    // Les lignes de la barre pour un texte tapé : « youtube » ou une adresse
    // proposent de l'ouvrir ; vide sinon
    QVariantList siteRows(const QString &text) const;
    QVariantMap searchRow(const QString &text) const;

private:
    ActionResult open(const Intent &intent);
    ActionResult search(const Intent &intent);

    Opener m_opener;

};

}
