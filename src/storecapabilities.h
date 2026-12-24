#pragma once

#include "core/nashicore.h"

#include <QCoreApplication>
#include <QVariantList>
#include <QVariantMap>

#include <functional>
#include <optional>

// Le Store par la ligne : « installe firefox », « installe un navigateur »,
// « installe ventoy » (l'AUR, après un avertissement), « retire vlc »,
// « mets tout à jour », « logiciels ». Le Store (nashi-store) fait le travail
// et dit la fin en notification ; StoreClient lui parle, un faux dans les
// tests. Rien n'attend : chaque réponse arrive par sa fonction « then ».
class StoreCapabilities
{
    Q_DECLARE_TR_FUNCTIONS(StoreCapabilities)

public:
    template<typename T>
    using Then = std::function<void(const T &)>;

    struct Sources {
        // Les logiciels qui répondent à une demande, les rangées du Store
        // (id, name, kind, sourceLabel, size, installed, busy, exact) ;
        // rien : le Store ne répond pas
        std::function<void(const QString &query, int limit, const Then<std::optional<QVariantList>> &then)> find;
        // Ce que l'AUR a sous ce nom (ses variantes : « -bin », « -git »)
        std::function<void(const QString &query, int limit, const Then<std::optional<QVariantList>> &then)> findAur;
        std::function<void(const QString &id, const Then<QVariantMap> &then)> details;
        std::function<void(const QString &id, const Then<bool> &then)> install;
        std::function<void(const QString &id, const Then<bool> &then)> remove;
        std::function<void(const QString &id, const Then<bool> &then)> update;
        std::function<void(const QString &id)> cancel;
        // Le nombre de logiciels qui se mettent à jour ; rien : pas de Store
        std::function<void(const Then<std::optional<int>> &then)> updateAll;
        // Les ensembles { id, name, missing } ; installer ce qui manque d'un
        // ensemble rend le nombre de logiciels lancés
        std::function<void(const Then<std::optional<QVariantList>> &then)> sets;
        std::function<void(const QString &set, const Then<int> &then)> installSet;
        // Les paquets d'Arch à mettre à jour ; -1 : pas encore vu
        std::function<void(const Then<int> &then)> systemUpdates;
        // Le système, sans terminal ; everything : puis les logiciels.
        // « started », « nothing » (à jour), « busy », ou vide : pas de réponse
        std::function<void(bool everything, const Then<QString> &then)> updateSystem;
        // page : « discover », « installed », « updates », « recipe » (la
        // fiche d'un logiciel de l'AUR, sa recette dépliée)
        std::function<void(const QString &page, const QString &id, const QString &query)> show;
    };

    explicit StoreCapabilities(const Sources &sources);

    void registerIn(Core::NashiCore &core);

private:
    using Reply = Core::Capability::Reply;

    void run(const Intent &intent, const Reply &done);
    static QString waiting(const Intent &intent);
    void install(const QString &query, const Reply &done);
    void installSet(const QVariantMap &set, const Reply &done);
    void installNamed(const QString &query, const Reply &done);
    // rows : ce que le catalogue a trouvé sans nom exact
    void installFound(const QString &query, const QVariantList &rows, const Reply &done);
    // confirmed : l'avertissement de l'AUR a eu son oui
    void installId(const QString &id, bool confirmed, const Reply &done);
    void aur(const QString &value, const Reply &done);
    void remove(const QString &query, const Reply &done);
    void removeId(const QString &id, const Reply &done);
    void update(const QString &query, const Reply &done);
    void updateAll(const Reply &done);
    void updateSystem(bool everything, const Reply &done);

    Sources m_sources;
};
