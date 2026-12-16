#pragma once

#include "tableformula.h"

// Un tableau au format libre OpenDocument (.ods), celui de LibreOffice : une
// feuille, les titres de colonne sur la première ligne.
namespace Ods {

struct Sheet {
    QStringList columns;
    Table::Rows rows;
    // Écrit par Nashi : le récrire ne fait rien perdre
    bool ours = false;
    // Faux : trop grand pour être lu en entier, on ne le récrit pas
    bool complete = true;
};

constexpr int MaxRows = 5000;
constexpr int MaxColumns = 26;

bool read(const QString &path, Sheet &sheet);
bool write(const QString &path, const Sheet &sheet, const QString &name);

}
