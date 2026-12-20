#pragma once

#include "core/nashicore.h"

#include <QCoreApplication>
#include <QVariantList>
#include <QVariantMap>

#include <functional>
#include <optional>

// Le Store par la ligne : « installe firefox », « installe un navigateur »,
// « installe ventoy » (l'AUR, après un avertissement), « retire vlc »,
// « mets tout à jour », « logiciels ». Le Store (nashi-store,
// D-Bus org.nashi.Store) fait le travail et dit la fin en notification ; ses
// réponses arrivent par des fonctions, que les tests remplacent.
class StoreCapabilities
{
    Q_DECLARE_TR_FUNCTIONS(StoreCapabilities)

public:
    struct Sources {
        // Les logiciels qui répondent à une demande, les rangées du Store
        // (id, name, kind, sourceLabel, size, installed, busy, exact).
        // wait : réveiller le Store et attendre son catalogue ; sinon, une
        // réponse tout de suite ou rien. Rien : le Store ne répond pas.
        std::function<std::optional<QVariantList>(const QString &query, int limit, bool wait)> find;
        // Ce que l'AUR a sous ce nom (ses variantes : « -bin », « -git ») ;
        // rien : le Store ne répond pas
        std::function<std::optional<QVariantList>(const QString &query, int limit)> findAur;
        std::function<QVariantMap(const QString &id)> details;
        std::function<bool(const QString &id, const QString &source)> install;
        std::function<bool(const QString &id)> remove;
        std::function<bool(const QString &id)> update;
        std::function<void(const QString &id)> cancel;
        // Le nombre de logiciels qui se mettent à jour ; rien : pas de Store
        std::function<std::optional<int>()> updateAll;
        // Les ensembles { id, name, missing } ; installer ce qui manque d'un
        // ensemble rend le nombre de logiciels lancés
        std::function<QVariantList()> sets;
        std::function<int(const QString &set)> installSet;
        // Les paquets d'Arch à mettre à jour ; -1 : pas encore vu
        std::function<int()> systemUpdates;
        std::function<bool()> updateSystem;
        // page : « discover », « installed », « updates », « recipe » (la
        // fiche d'un logiciel de l'AUR, sa recette dépliée)
        std::function<void(const QString &page, const QString &id, const QString &query)> show;
        // Réveille le Store pendant qu'on tape
        std::function<void()> wake;
    };

    explicit StoreCapabilities(const Sources &sources);

    void registerIn(Core::NashiCore &core);

private:
    ActionResult run(const Intent &intent);
    QVariantList answer(const Intent &intent) const;
    ActionResult install(const QString &query);
    // confirmed : l'avertissement de l'AUR a eu son oui
    ActionResult installId(const QString &id, bool confirmed = false);
    ActionResult aur(const QString &value);
    ActionResult remove(const QString &query);
    ActionResult removeId(const QString &id);
    ActionResult update(const QString &query);

    Sources m_sources;
};
