#pragma once

#include "storelogic.h"

#include <QByteArray>
#include <QList>
#include <QMap>
#include <QString>

// La recette d'un paquet de l'AUR : tous les fichiers qui l'accompagnent, pas
// seulement le PKGBUILD. Un « .install » s'exécute en root, un correctif change
// le programme : une recette détournée peut s'y cacher.
struct Recipe {
    struct File {
        QByteArray hash;
        // Vide pour un fichier binaire ou trop gros : « readable » le dit
        QString text;
        bool readable = false;
    };
    QMap<QString, File> files;

    bool isEmpty() const { return files.isEmpty(); }
    // Deux recettes de même empreinte sont identiques, au .SRCINFO près
    // (un résumé que makepkg ne lit pas)
    QByteArray fingerprint() const;
    // Celle d'un dossier ; vide s'il est illisible
    static Recipe read(const QString &folder);
};

// Ce qui a changé dans une recette depuis la dernière construction ici
struct RecipeChange {
    struct File {
        enum Status { Added, Removed, Changed };
        QString name;
        Status status = Changed;
        // Faux : un binaire, il n'y a rien à montrer
        bool readable = true;
        QList<StoreLogic::DiffLine> lines;
    };
    QString base;
    // Faux : jamais construite par Nashi, tout est à lire
    bool known = false;
    // L'empreinte de la nouvelle recette : c'est elle qu'on accepte
    QByteArray fingerprint;
    QList<File> files;

    static RecipeChange between(const QString &base, const Recipe &before, const Recipe &after);
};

// Les recettes déjà construites, une par paquet de base
class RecipeBook
{
public:
    explicit RecipeBook(const QString &folder) : m_folder(folder) {}

    Recipe load(const QString &base) const;
    bool save(const QString &base, const Recipe &recipe) const;

private:
    QString path(const QString &base) const { return m_folder + u'/' + base + QStringLiteral(".json"); }

    QString m_folder;
};
