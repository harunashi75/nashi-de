#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>

// Le Store (design/calme/logiciels.html) sans interface ni système : ce qui
// se décide sur du texte, pour être testé (tst_store).
namespace StoreLogic
{
// Les catégories de la surface, dans l'ordre : des identifiants stables, le
// mot affiché vient de categoryLabel()
QStringList categories();
QString categoryLabel(const QString &category);
// La catégorie d'une app d'après celles d'AppStream (freedesktop) ;
// « tools » quand rien ne correspond
QString categoryOf(const QStringList &appstreamCategories);

// Ce qu'est l'app en un ou deux mots (« navigateur », « dessin ») d'après
// ses catégories AppStream ; vide si aucune n'est assez précise
QString kindWord(const QStringList &appstreamCategories);

// « org.mozilla.firefox.desktop » et « org.mozilla.firefox » : la même app
QString normalizedId(const QString &componentId);

// Un nom de paquet que l'assistant root accepte : ce que pacman permet,
// jamais une option
bool validPackageName(const QString &name);

// Un souhait (« navigateur », « dessiner », « jouer ») : les catégories
// AppStream qui y répondent, vide sinon. Français et anglais.
QStringList wishCategories(const QString &word);

// Une demande sans ses articles ni ses tournures (« un navigateur », « de
// quoi jouer », « un logiciel pour dessiner ») : « navigateur », « jouer »,
// « dessiner ». Français et anglais.
QString bareQuery(const QString &query);

// Le texte d'une description AppStream (<p>, <ul><li>) en paragraphes
QStringList paragraphs(const QString &markup);

// Ce qu'une app Flatpak peut toucher, d'après son fichier metadata :
// des paires { ce que c'est, jusqu'où }, traduites
struct Permission {
    QString what;
    QString reach;
    // Rien (« non ») : écrit en pâle
    bool none = false;
    // Sort du bac à sable ou voit tous les fichiers : écrit en chaud
    bool wide = false;
};
QList<Permission> flatpakPermissions(const QByteArray &metadata);

// La progression d'une opération de pacman (sortie en anglais, LC_ALL=C)
struct PacmanProgress {
    int downloaded = 0;
    int installed = 0;
    // Le nombre de paquets à traiter, s'il est connu ; 0 sinon
    int total = 0;
    // Lu sur une ligne « error: » : la raison d'un échec
    QString error;

    // 0…1, ou -1 tant que rien n'est mesurable
    double fraction() const;
    // Lit une ligne de pacman ; vrai si quelque chose a changé
    bool read(const QString &line);
};

// La mise à jour du système : la sortie de nashi-store-update (ses lignes
// « :nashi: » et celles de pacman)
struct UpdateProgress {
    enum Phase { Waiting, Download, Install, Stopped, Done };
    Phase phase = Waiting;
    // Le nombre de paquets, connu une fois les dépendances résolues ; 0 sinon
    int total = 0;
    int downloaded = 0;
    qint64 downloadSize = 0;
    // Les paquets commencés, dans l'ordre : le dernier est en cours
    QStringList started;
    // Les paquets sont là, pacman finit (noyau, caches…)
    bool finishing = false;
    int exitCode = 0;
    // La dernière ligne « error: »
    QString error;
    // Deux paquets qui ne peuvent pas vivre ensemble
    QStringList conflict;

    // Lit une ligne ; vrai si quelque chose a changé
    bool read(const QString &line);
    // Ce paquet est installé
    bool finished(const QString &package) const;
};
QString updateFailure(const UpdateProgress &progress);

// Un paquet à mettre à jour (une ligne de checkupdates)
struct SystemPackage {
    QString name;
    QString from;
    QString to;
    // Ce qu'il reste à télécharger ; 0 : inconnu, ou déjà là
    qint64 size = 0;
};
QList<SystemPackage> systemPackages(const QByteArray &checkupdates);
// Le groupe d'un paquet : « nashi », « kernel » ou « other »
QString packageGroup(const QString &package);
// Ce qu'il faut après la mise à jour de ces paquets : « reboot », « session »
// ou rien
QString restartAfter(const QStringList &packages);

// Le message à montrer pour un échec de pacman (ou de pkexec)
QString pacmanFailure(int exitCode, const QString &error);

// Le rang d'une app pour une recherche : 0 ne correspond pas, plus c'est
// grand mieux c'est. « name » et « words » (résumé, mots-clés, catégories)
// sont comparés sans casse ni accents.
int searchScore(const QString &query, const QString &name, const QString &words);
// Sans casse ni accents
QString folded(const QString &text);

// « 98 Mo », « 1,2 Go » ; vide pour une taille inconnue
QString sizeText(qint64 bytes);

// Les tailles « Installed Size : 260.50 MiB » de pacman -Si, en octets
qint64 pacmanSize(const QString &text);

// Un paquet de l'AUR, tel que l'API RPC (v5) le décrit
struct AurPackage {
    QString name;
    QString base;
    QString version;
    QString description;
    QString url;
    QString maintainer;
    QStringList licenses;
    QStringList keywords;
    // Seulement dans les réponses « info »
    QStringList depends;
    QStringList makeDepends;
    QStringList provides;
    int votes = 0;
    double popularity = 0;
    bool outOfDate = false;
};
// Les paquets d'une réponse de l'API ; vide et *error rempli si elle n'en
// est pas une
QList<AurPackage> aurPackages(const QByteArray &json, QString *error = nullptr);
// Les variantes d'un même logiciel : « ventoy », « ventoy-bin », « ventoy-git »
bool sameFamily(const QString &query, const QString &package);

// « java-runtime>=11 » : « java-runtime »
QString dependencyName(const QString &dependency);

// Comme vercmp de pacman : <0, 0 ou >0 ([epoch:]version[-release])
int vercmp(const QString &a, const QString &b);

// Le paquet d'un fichier construit par makepkg
// (« /…/ventoy-bin-1.1.19-2-x86_64.pkg.tar.zst » : « ventoy-bin ») ; vide
// si ce n'est pas un nom de fichier de paquet
QString packageOfFile(const QString &path);

// Une ligne d'une comparaison ; Gap : des lignes identiques passées
struct DiffLine {
    enum Kind { Same, Added, Removed, Gap };
    Kind kind = Same;
    QString text;
};
// Ce qui change entre deux textes, avec « context » lignes autour
QList<DiffLine> lineDiff(const QString &before, const QString &after, int context = 2);
// Un texte venu d'ailleurs, à lire tel qu'il est : les caractères invisibles
// ou qui changent le sens de lecture deviennent « � »
QString visibleText(const QString &text);

// Le message à montrer pour un échec de makepkg, d'après sa sortie
QString makepkgFailure(int exitCode, const QString &output);
}
