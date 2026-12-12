#pragma once

#include "nashicore.h"

#include <QCoreApplication>
#include <QVariantList>

#include <functional>
#include <optional>

namespace Core {

// Nashi Web comme capacité du système : ouvrir un site ou une recherche, naviguer
// dans les pages ouvertes, les fermer. Les pages sont celles de nashi-web
// (org.nashi.Web), que Nashi Spatial dispose comme toute fenêtre.
class WebCapabilities
{
    Q_DECLARE_TR_FUNCTIONS(WebCapabilities)

public:
    // Le lien avec nashi-web ; absent : D-Bus (org.nashi.Web). Les tests le remplacent
    struct Gateway {
        // Demande sans attendre la réponse (le service démarre à la demande)
        std::function<void(const QString &method, const QString &argument)> post;
        // Demande avec réponse : vrai ou faux ; absent si nashi-web n'est pas lancé
        std::function<std::optional<bool>(const QString &method, const QString &target)> call;
        // Les pages : { id, title, url, active }
        std::function<QVariantList()> pages;
    };

    explicit WebCapabilities(const Gateway &gateway = {});

    void registerIn(NashiCore &core);

    // Les lignes de la barre pour un texte tapé : « youtube » ou une adresse
    // proposent de l'ouvrir ; vide sinon
    QVariantList siteRows(const QString &text) const;
    QVariantMap searchRow(const QString &text) const;

private:
    ActionResult open(const Intent &intent);
    ActionResult search(const Intent &intent);
    ActionResult navigate(const Intent &intent);
    QVariantList answerList(const Intent &intent) const;

    Gateway m_gateway;
};

}
