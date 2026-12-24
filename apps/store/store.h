#pragma once

#include "catalog.h"
#include "recipe.h"
#include "storelogic.h"

#include <QHash>
#include <QObject>
#include <QSet>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class AurBackend;
class FlatpakBackend;
class PacmanBackend;
class SystemUpdater;

// Le Store (design/calme/logiciels.html) : un catalogue, trois sources
// (Flathub si l'éditeur est vérifié, sinon Arch officiel, l'AUR signalé), et
// les opérations en cours. La surface et la ligne (D-Bus) passent par lui.
// Les logiciels de l'AUR n'ont pas de catalogue : ils viennent des
// recherches et des paquets déjà installés, avec un id « aur:nom ».
class Store : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Créé par nashi-store")

    Q_PROPERTY(bool ready READ ready NOTIFY changed)
    // Change à chaque nouvelle : la surface relit ses listes
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    Q_PROPERTY(int installedCount READ installedCount NOTIFY changed)
    Q_PROPERTY(int updateCount READ updateCount NOTIFY changed)
    // Les paquets d'Arch à mettre à jour (le système) ; -1 : pas encore vu
    Q_PROPERTY(int systemUpdates READ systemUpdates NOTIFY changed)
    Q_PROPERTY(bool checking READ checking NOTIFY changed)
    Q_PROPERTY(bool flatpak READ flatpak NOTIFY changed)
    // La mise à jour du système : { state, fraction, done, total, size, stoppable } ;
    // state : « » (rien), « asking » (mot de passe), « download », « install »,
    // « finishing »
    Q_PROPERTY(QVariantMap systemUpdate READ systemUpdate NOTIFY changed)
    // Comment la dernière s'est finie : { ok, count, restart, error, untouched } ;
    // vide : rien à dire. restart : « reboot », « session » ou rien
    Q_PROPERTY(QVariantMap outcome READ outcome NOTIFY changed)
    // Système et logiciels ensemble, et ce qu'il y a à télécharger
    Q_PROPERTY(int totalUpdates READ totalUpdates NOTIFY changed)
    Q_PROPERTY(QString updateSize READ updateSize NOTIFY changed)
    // Une opération est en cours
    Q_PROPERTY(bool busy READ busy NOTIFY changed)

public:
    // Pour les tests : des backends faits à la main
    Store(StoreCatalog *catalog, FlatpakBackend *flatpak, PacmanBackend *pacman, QObject *parent = nullptr);
    explicit Store(QObject *parent = nullptr);

    bool ready() const;
    int revision() const { return m_revision; }
    int installedCount() const;
    int updateCount() const;
    int systemUpdates() const;
    // Les mises à jour se vérifient (et les versions de l'AUR se lisent)
    bool checking() const { return m_checking > 0 || m_aurDescribing > 0; }
    bool flatpak() const;
    bool busy() const;
    QVariantMap systemUpdate() const;
    QVariantMap outcome() const { return m_outcome; }
    int totalUpdates() const;
    QString updateSize() const;
    // Le noyau attend sa mise à jour
    bool kernelUpdate() const;
    // La dernière vérification a abouti partout
    bool updatesKnown() const;

    // Qui met le système à jour ; sans lui, seul le terminal reste
    void setUpdater(SystemUpdater *updater);
    // L'AUR, s'il est là
    void setAur(AurBackend *aur);
    // Charge le catalogue et l'état du système
    void start();

    Q_INVOKABLE QStringList categories() const;
    Q_INVOKABLE QString categoryLabel(const QString &category) const;

    // Les lignes de la surface, des maps { id, name, kind, source, size,
    // installed, update, busy, verb, progress, aur, review }. Avec une recherche,
    // ce qui vient de l'AUR suit, une fois searchAur() fini.
    Q_INVOKABLE QVariantList discover(const QString &category, const QString &query, int limit = 300) const;
    // Cherche dans l'AUR ; changed() ensuite, aurSearchDone() aussi
    Q_INVOKABLE void searchAur(const QString &query);
    // La recherche de l'AUR pour ce texte est faite
    bool aurSearched(const QString &query) const;
    bool aurSearching() const { return !m_aurSearching.isEmpty(); }
    // Ce que l'AUR répond pour la ligne : les variantes du nom d'abord ;
    // exact : le seul paquet de ce nom
    QVariantList findAur(const QString &query, int limit = 4) const;
    // La recette (PKGBUILD) d'un logiciel de l'AUR : dans details() ensuite
    Q_INVOKABLE void readRecipe(const QString &id);
    Q_INVOKABLE QVariantList installedApps(const QString &query = {}) const;
    Q_INVOKABLE QVariantList updatableApps(const QString &query = {}) const;
    // Une app à essayer, pas encore installée
    Q_INVOKABLE QVariantMap pick() const;
    // Les ensembles : { id, name, apps (noms), missing, ids }
    Q_INVOKABLE QVariantList sets() const;
    Q_INVOKABLE QVariantList setApps(const QString &set) const;
    // La fiche : la ligne, plus paragraphs, developer, license, version,
    // sources [{ id, label, version, size }], permissions [{ what, reach, none, wide }]
    Q_INVOKABLE QVariantMap details(const QString &id) const;
    // Ce qui répond à une demande (« firefox », « un navigateur ») : la
    // meilleure d'abord ; exact : le nom même. De l'AUR, ce qui est
    // installé ou déjà cherché (findAur() cherche).
    Q_INVOKABLE QVariantList find(const QString &query, int limit = 5) const;

    // source : « flathub », « arch », « aur », ou vide pour la source par défaut
    Q_INVOKABLE bool install(const QString &id, const QString &source = {});
    Q_INVOKABLE bool remove(const QString &id);
    Q_INVOKABLE bool update(const QString &id);
    // Pour l'AUR, une recette qui a changé arrête la mise à jour, et des
    // recettes venues en plus arrêtent l'installation : la rangée
    // porte « review », la fiche ce qui change (recipeChanges), et done()
    // échoue. acceptRecipe() la reprend, avec cette recette-là seulement.
    Q_INVOKABLE bool acceptRecipe(const QString &id);
    Q_INVOKABLE int updateAll();
    Q_INVOKABLE int installSet(const QString &set);
    Q_INVOKABLE void cancel(const QString &id);
    Q_INVOKABLE bool launch(const QString &id);
    Q_INVOKABLE void checkUpdates();
    // Les rangées du système : { id, name, kind, info, names, busy, progress, done }
    Q_INVOKABLE QVariantList systemRows() const;
    // Le système, sans terminal ; faux si c'est impossible ou déjà en cours
    Q_INVOKABLE bool updateSystem();
    // Le système, puis les logiciels une fois qu'il est à jour
    Q_INVOKABLE bool updateEverything();
    // Seulement pendant le téléchargement
    Q_INVOKABLE void stopSystemUpdate();
    // Répondre soi-même à pacman, dans Nashi Terminal
    Q_INVOKABLE bool updateInTerminal();
    Q_INVOKABLE void dismissOutcome();
    // « reboot » ou « logout », par Nashi Core
    Q_INVOKABLE void endSession(const QString &what) const;

    QVariantMap row(const StoreApp &app) const;

signals:
    void changed();
    // verb : « install », « remove », « update »
    void started(const QString &id, const QString &verb);
    void done(const QString &id, const QString &verb, bool ok, const QString &message);
    void aurSearchDone(const QString &key);
    // La mise à jour du système est finie (outcome()), sauf si elle a été annulée
    void systemDone(bool ok);

private:
    struct Operation {
        QString verb;
        QString source;
        int backendOperation = 0;
        double progress = -1;
    };

    void bump();
    void systemFinished(bool ok, bool cancelled, const QString &error);
    QString installedSource(const StoreApp &app) const;
    QString defaultSource(const StoreApp &app) const;
    bool hasUpdate(const StoreApp &app) const;
    bool run(const StoreApp &app, const QString &verb, const QString &source);
    void backendFinished(const QString &source, int operation, bool ok, const QString &error);
    void backendProgress(const QString &source, int operation, double fraction);
    QString appFor(const QString &source, int operation) const;
    bool shown(const StoreApp &app) const;
    const StoreApp *appById(const QString &id) const;
    void describeAur(const QStringList &names);
    void learnAur(const QList<StoreLogic::AurPackage> &packages);
    QVariantList aurRows(const QString &query, bool searched) const;
    QVariantMap aurDetails(const StoreApp &app, QVariantMap result) const;
    QList<StoreApp> sortedAur() const;
    bool aurInstalled(const StoreApp &app) const;

    StoreCatalog *m_catalog;
    FlatpakBackend *m_flatpak;
    PacmanBackend *m_pacman;
    AurBackend *m_aur = nullptr;
    SystemUpdater *m_updater = nullptr;
    QVariantMap m_outcome;
    // Les logiciels suivent le système
    bool m_everything = false;
    // Ce qu'on sait des paquets de l'AUR : par id (« aur:nom »)
    QHash<QString, StoreApp> m_aurApps;
    // et ce que l'AUR en dit, par nom de paquet
    QHash<QString, StoreLogic::AurPackage> m_aurPackages;
    // Les paquets étrangers déjà demandés à l'AUR
    QSet<QString> m_aurAsked;
    // Les réponses de l'AUR attendues pour des descriptions
    int m_aurDescribing = 0;
    // La dernière recherche faite, ses résultats (des noms), celle en cours
    // et celle qui attend
    QString m_aurQuery;
    bool m_aurQueryFailed = false;
    QStringList m_aurResults;
    QString m_aurSearching;
    QString m_aurWanted;
    // Les recettes lues, par paquet de base ; vide : illisible
    QHash<QString, QString> m_recipes;
    QSet<QString> m_recipesAsked;
    // Les mises à jour qui attendent une lecture, par id
    QHash<QString, QList<RecipeChange>> m_reviews;
    // Ce qui attend la lecture : « install » ou « update »
    QHash<QString, QString> m_reviewVerbs;
    QHash<QString, Operation> m_operations;
    int m_revision = 0;
    int m_checking = 0;
    bool m_described = false;
    // Chaque source a été lue une fois (ce qui est installé)
    bool m_flatpakSeen = false;
    bool m_pacmanSeen = false;
};
