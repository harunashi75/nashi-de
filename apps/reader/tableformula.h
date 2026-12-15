#pragma once

#include <QHash>
#include <QList>
#include <QStringList>

#include <functional>
#include <optional>

// Les calculs d'un tableau : « =c1*2 », « =somme(c) », « =somme(a1:a3) ».
// La lettre est la colonne, le numéro la ligne sous les titres. De quoi
// compter, pas plus.
namespace Table {

using Rows = QList<QStringList>;

// Un nombre écrit à la main : « 12 », « -3,5 »
std::optional<double> number(const QString &text);

// Ce que la case montre : le texte, ou le résultat de son calcul (« ? » si
// le calcul ne se comprend pas ou tourne en rond)
class Evaluator
{
public:
    explicit Evaluator(const Rows &rows) : m_rows(rows) {}
    QString shown(int row, int column);

private:
    friend class Parser;
    std::optional<double> value(int row, int column);
    std::optional<double> columnSum(int column, int ownRow, int ownColumn);

    const Rows &m_rows;
    // Résultats déjà calculés ; vide pendant le calcul (boucle)
    QHash<quint64, std::optional<double>> m_done;
};

// Récrit les références après un déplacement : « row » et « column » donnent
// la nouvelle place, -1 pour ce qui a disparu. Les plages ne bougent que
// si « ranges » est vrai (pas pendant un tri).
QString moved(const QString &formula, const std::function<int(int)> &row,
              const std::function<int(int)> &column, bool ranges);

// Vers et depuis les formules d'un fichier ODF. « row », « column » : la case
// qui porte la formule. Vide : ce calcul n'est pas des nôtres.
QString toOdf(const QString &formula, int row, int column, int rowCount);
QString fromOdf(const QString &formula, int row, int column, int rowCount);

}
