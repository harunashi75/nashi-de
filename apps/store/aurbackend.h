#pragma once

#include "recipe.h"
#include "storelogic.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QUrl>

#include <functional>

class PacmanBackend;
class QNetworkAccessManager;
class QProcess;

// L'AUR : chercher et décrire par son API (RPC v5), lire la recette
// (PKGBUILD), et installer. Installer, c'est : trouver les dépendances (les
// dépôts d'Arch d'abord, l'AUR ensuite, récursivement), installer celles des
// dépôts, puis pour chaque paquet de l'AUR, dépendances d'abord : construire
// sa recette avec makepkg en utilisateur, et installer le paquet obtenu par
// l'assistant root (PacmanBackend, verbe « local »).
//
// Les recettes sont toutes téléchargées avant de toucher à quoi que ce soit.
// Une mise à jour dont une recette diffère de la dernière construite ici
// s'arrête là, comme une installation qui fait venir de l'AUR d'autres
// recettes jamais construites : recipeChanged() les donne, et run() reprend
// une fois ces recettes-là, et elles seules, acceptées (approve()).
class AurBackend : public QObject
{
    Q_OBJECT

public:
    // Télécharge une adresse ; done(ok, contenu)
    using Fetch = std::function<void(const QUrl &url, std::function<void(bool ok, const QByteArray &data)> done)>;

    explicit AurBackend(PacmanBackend *pacman, QObject *parent = nullptr);

    // makepkg est là
    bool available() const;
    // Où les recettes sont construites : ~/.cache/nashi-store/aur
    QString buildFolder() const { return m_folder; }

    // Les paquets dont le nom contient ce texte ; searched() ensuite
    void search(const QString &text);
    // Ce que l'AUR sait de ces paquets ; described() ensuite
    void describe(const QStringList &names);
    // La recette (PKGBUILD) d'un paquet de base ; recipeRead() ensuite
    void readRecipe(const QString &base);

    // verb : « install » ou « update » (reconstruire)
    int run(const QString &verb, const QString &package);
    void cancel(int operation);
    // Quelqu'un a lu cette recette et dit oui ; valable pour cette empreinte
    void approve(const QString &base, const QByteArray &fingerprint) { m_approved.insert(base, fingerprint); }

    // Pour les tests : d'autres téléchargements, programmes et dossiers
    void setFetch(Fetch fetch) { m_fetch = std::move(fetch); }
    void setPrograms(const QString &pacman, const QString &makepkg, const QString &tar);
    void setBuildFolder(const QString &folder) { m_folder = folder; }
    // Où les recettes déjà construites sont gardées
    void setRecipeFolder(const QString &folder) { m_book = RecipeBook(folder); }

    // L'API accepte de longues listes, mais pas sans fin : describe()
    // demande par lots
    static constexpr qsizetype infoBatch = 150;

    static QUrl infoUrl(const QStringList &names);
    static QUrl searchUrl(const QString &text);
    static QUrl recipeUrl(const QString &base);
    static QUrl snapshotUrl(const QString &base);

signals:
    void searched(const QString &text, const QList<StoreLogic::AurPackage> &packages, const QString &error);
    void described(const QList<StoreLogic::AurPackage> &packages);
    // L'AUR n'a pas répondu pour ces paquets
    void describeFailed(const QStringList &names);
    void recipeRead(const QString &base, const QString &text, bool ok);
    // Une lecture est attendue ; finished() suit, en échec
    void recipeChanged(int operation, const QList<RecipeChange> &changes);
    void progress(int operation, double fraction);
    void finished(int operation, bool ok, const QString &error);

private:
    struct Job {
        int operation = 0;
        QString verb;
        QString target;
        // Les paquets de l'AUR à construire, par nom
        QHash<QString, StoreLogic::AurPackage> aur;
        // Les dépendances déjà regardées
        QSet<QString> seen;
        // Les paquets ajoutés dont les dépendances restent à regarder
        QStringList unexpanded;
        // Les paquets virtuels et celui de l'AUR choisi pour les fournir
        QHash<QString, QString> providers;
        // À installer depuis les dépôts
        QStringList repo;
        // Les paquets de base dans l'ordre de construction
        QStringList order;
        // et leurs recettes, telles que téléchargées
        QHash<QString, Recipe> recipes;
        int step = 0;
        int steps = 1;
        bool cancelled = false;
    };

    void startNext();
    void resolve(const QStringList &names);
    void provide(QStringList missing, QStringList found);
    // Qui fournit quoi parmi les paquets de l'AUR de ce travail
    QHash<QString, QString> providers() const;
    void expand();
    void classify(const QStringList &dependencies);
    void plan();
    void download(int index);
    // Faux : une recette a changé, le travail s'arrête
    bool review();
    void installRepo();
    void build(int index);
    void make(int index);
    void installBuilt(int index, const QStringList &files);
    void advance();
    void finish(bool ok, const QString &error);
    // Un programme en utilisateur, en anglais ; done(code, sortie)
    void runProcess(const QString &program, const QStringList &args, const QString &folder,
                    std::function<void(int code, const QString &output)> done);
    void defaultFetch(const QUrl &url, std::function<void(bool, const QByteArray &)> done);

    PacmanBackend *m_pacman;
    QNetworkAccessManager *m_network = nullptr;
    Fetch m_fetch;
    QString m_pacmanProgram;
    QString m_makepkg;
    QString m_tar;
    QString m_folder;
    RecipeBook m_book;
    QHash<QString, QByteArray> m_approved;
    QList<Job> m_queue;
    Job m_job;
    bool m_running = false;
    // L'opération de PacmanBackend en cours pour ce travail
    int m_pacmanOperation = 0;
    std::function<void(bool ok, const QString &error)> m_afterPacman;
    QProcess *m_process = nullptr;
    int m_next = 0;
};
