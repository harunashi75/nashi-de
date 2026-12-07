#pragma once

#include <QCollator>
#include <QLocale>

namespace Nashi {

// Comparateur pour trier des noms : « photo2 » avant « photo10 », sans
// tenir compte de la casse ni des accents.
//
// Avec la locale C (l'ISO live démarre en C.UTF-8, comme un système non
// configuré), Qt compare octet par octet et ignore ces réglages : on
// prend alors l'anglais, qui trie sans surprise.
inline QCollator collator()
{
    const QLocale locale = QLocale().language() == QLocale::C ? QLocale(QLocale::English) : QLocale();
    QCollator result(locale);
    result.setNumericMode(true);
    result.setCaseSensitivity(Qt::CaseInsensitive);
    return result;
}

// Compare deux noms avec ce comparateur (créé une fois : le réglage de la
// langue ne change pas en cours de route, sauf dans nashi-install, qui
// appelle collator() lui-même)
inline int compareNames(const QString &a, const QString &b)
{
    static const QCollator shared = collator();
    return shared.compare(a, b);
}

}
