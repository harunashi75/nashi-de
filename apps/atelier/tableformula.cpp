#include "tableformula.h"

#include <QRegularExpression>

#include <cmath>

using namespace Qt::StringLiterals;

namespace Table {

namespace {

// Au-delà, une chaîne de calculs épuiserait la pile
constexpr int MaxDepth = 200;

quint64 key(int row, int column)
{
    return (quint64(row) << 16) | quint64(column);
}

QString reference(int row, int column)
{
    return QChar(u'a' + column) + QString::number(row + 1);
}

}

std::optional<double> number(const QString &text)
{
    static const QRegularExpression pattern(u"^\\s*-?\\d+([.,]\\d+)?\\s*$"_s);
    if (!pattern.match(text).hasMatch())
        return std::nullopt;
    return QString(text).trimmed().replace(u',', u'.').toDouble();
}

// Descente récursive : somme, produit, facteur
class Parser
{
public:
    Parser(Evaluator &cells, const QString &text, int row, int column)
        : m_cells(cells), m_text(text.toLower().remove(u' ').replace(u',', u'.')), m_row(row), m_column(column) {}

    std::optional<double> parse()
    {
        const auto result = sum();
        return m_at == m_text.size() && result && std::isfinite(*result) ? result : std::nullopt;
    }

private:
    QChar peek() const { return m_at < m_text.size() ? m_text.at(m_at) : QChar(); }
    bool take(QChar wanted)
    {
        if (peek() != wanted)
            return false;
        ++m_at;
        return true;
    }

    std::optional<double> sum()
    {
        auto total = product();
        while (total && (peek() == u'+' || peek() == u'-')) {
            const bool minus = m_text.at(m_at++) == u'-';
            const auto next = product();
            if (!next)
                return std::nullopt;
            *total += minus ? -*next : *next;
        }
        return total;
    }

    std::optional<double> product()
    {
        auto total = factor();
        while (total && (peek() == u'*' || peek() == u'/')) {
            const bool divide = m_text.at(m_at++) == u'/';
            const auto next = factor();
            if (!next || (divide && *next == 0))
                return std::nullopt;
            *total = divide ? *total / *next : *total * *next;
        }
        return total;
    }

    std::optional<double> factor()
    {
        if (++m_depth > 40)
            return std::nullopt;
        const auto result = atom();
        --m_depth;
        return result;
    }

    std::optional<double> atom()
    {
        if (take(u'-')) {
            const auto value = factor();
            return value ? std::optional<double>(-*value) : std::nullopt;
        }
        if (take(u'(')) {
            const auto value = sum();
            return take(u')') ? value : std::nullopt;
        }
        static const QRegularExpression total(u"\\G(?:somme|sum)\\((?:([a-z])|([a-z])(\\d{1,5}):([a-z])(\\d{1,5}))\\)"_s);
        static const QRegularExpression cell(u"\\G([a-z])(\\d{1,5})"_s);
        static const QRegularExpression digits(u"\\G\\d+(\\.\\d+)?"_s);
        if (const auto found = total.match(m_text, m_at); found.hasMatch()) {
            m_at = found.capturedEnd();
            if (!found.captured(1).isEmpty())
                return m_cells.columnSum(found.captured(1).at(0).unicode() - u'a', m_row, m_column);
            double result = 0;
            const int first = found.captured(3).toInt() - 1, last = found.captured(5).toInt() - 1;
            const int left = found.captured(2).at(0).unicode() - u'a', right = found.captured(4).at(0).unicode() - u'a';
            for (int r = qMax(0, first); r <= last && r < m_cells.m_rows.size(); ++r) {
                for (int c = left; c <= right; ++c) {
                    const auto value = m_cells.value(r, c);
                    if (!value)
                        return std::nullopt;
                    result += *value;
                }
            }
            return result;
        }
        if (const auto found = cell.match(m_text, m_at); found.hasMatch()) {
            m_at = found.capturedEnd();
            return m_cells.value(found.captured(2).toInt() - 1, found.captured(1).at(0).unicode() - u'a');
        }
        if (const auto found = digits.match(m_text, m_at); found.hasMatch()) {
            m_at = found.capturedEnd();
            return found.captured().toDouble();
        }
        return std::nullopt;
    }

    Evaluator &m_cells;
    QString m_text;
    qsizetype m_at = 0;
    int m_row;
    int m_column;
    int m_depth = 0;
};

// La valeur d'une case dans un calcul : un texte ou une case vide compte pour
// zéro ; vide (nullopt) si son propre calcul échoue ou boucle
std::optional<double> Evaluator::value(int row, int column)
{
    if (row < 0 || row >= m_rows.size() || column < 0 || column >= m_rows.at(row).size())
        return 0.0;
    const QString text = m_rows.at(row).at(column);
    if (!text.startsWith(u'='))
        return number(text).value_or(0.0);
    const quint64 at = key(row, column);
    if (const auto it = m_done.constFind(at); it != m_done.cend())
        return *it;
    if (m_done.size() > MaxDepth && m_done.size() > m_rows.size() * m_rows.at(row).size())
        return std::nullopt;
    m_done.insert(at, std::nullopt);
    static thread_local int depth = 0;
    if (depth >= MaxDepth)
        return std::nullopt;
    ++depth;
    const auto result = Parser(*this, text.mid(1), row, column).parse();
    --depth;
    m_done.insert(at, result);
    return result;
}

// « somme(c) » : toute la colonne, sans la case qui demande
std::optional<double> Evaluator::columnSum(int column, int ownRow, int ownColumn)
{
    double result = 0;
    for (int r = 0; r < m_rows.size(); ++r) {
        if (r == ownRow && column == ownColumn)
            continue;
        const auto next = value(r, column);
        if (!next)
            return std::nullopt;
        result += *next;
    }
    return result;
}

QString Evaluator::shown(int row, int column)
{
    const QString text = m_rows.value(row).value(column);
    if (!text.startsWith(u'='))
        return text;
    const auto result = value(row, column);
    if (!result)
        return u"?"_s;
    QString written = QString::number(std::round(*result * 100) / 100, 'f', 2);
    while (written.endsWith(u'0'))
        written.chop(1);
    if (written.endsWith(u'.'))
        written.chop(1);
    return written == "-0"_L1 ? u"0"_s : written;
}

QString moved(const QString &formula, const std::function<int(int)> &row,
              const std::function<int(int)> &column, bool ranges)
{
    if (!formula.startsWith(u'='))
        return formula;
    // Une plage, une somme de colonne, ou une case
    static const QRegularExpression pattern(
        u"([a-z])(\\d{1,5}):([a-z])(\\d{1,5})|\\((\\s*)([a-z])(\\s*)\\)|\\b([a-z])(\\d{1,5})\\b"_s,
        QRegularExpression::CaseInsensitiveOption);
    const auto letter = [](const QString &text) { return text.at(0).toLower().unicode() - u'a'; };
    bool lost = false;
    const auto place = [&](int r, int c) {
        const int newRow = row(r), newColumn = column(c);
        lost = lost || newRow < 0 || newColumn < 0 || newColumn > 25;
        return lost ? u"?"_s : reference(newRow, newColumn);
    };
    QString result;
    qsizetype done = 0;
    for (auto it = pattern.globalMatch(formula); it.hasNext();) {
        const auto found = it.next();
        QString next = found.captured();
        if (!found.captured(1).isEmpty()) {
            if (ranges)
                next = place(found.captured(2).toInt() - 1, letter(found.captured(1))) + u':'
                    + place(found.captured(4).toInt() - 1, letter(found.captured(3)));
        } else if (!found.captured(6).isEmpty()) {
            const int c = column(letter(found.captured(6)));
            lost = lost || c < 0 || c > 25;
            next = u'(' + (lost ? u"?"_s : QString(QChar(u'a' + c))) + u')';
        } else {
            next = place(found.captured(9).toInt() - 1, letter(found.captured(8)));
        }
        result += formula.mid(done, found.capturedStart() - done) + next;
        done = found.capturedEnd();
    }
    return result + formula.mid(done);
}

// Dans le fichier, la ligne 1 porte les titres : « c1 » y devient « .C2 »
QString toOdf(const QString &formula, int row, int column, int rowCount)
{
    if (!formula.startsWith(u'='))
        return {};
    // Un calcul que l'on ne sait pas faire reste du texte
    const Rows nothing { QStringList(26) };
    QString text = formula.mid(1).toLower().remove(u' ').replace(u',', u'.');
    static const QRegularExpression allowed(
        u"^(?:(?:somme|sum)\\((?:[a-z]|[a-z]\\d{1,5}:[a-z]\\d{1,5})\\)|[a-z]\\d{1,5}|\\d+(?:\\.\\d+)?|[-+*/()])+$"_s);
    if (!allowed.match(text).hasMatch())
        return {};

    const auto cell = [](const QString &letter, int line) {
        return letter.toUpper() + QString::number(line + 1);
    };
    static const QRegularExpression token(
        u"(?:somme|sum)\\((?:([a-z])|([a-z])(\\d+):([a-z])(\\d+))\\)|([a-z])(\\d+)"_s);
    QString result;
    qsizetype done = 0;
    for (auto it = token.globalMatch(text); it.hasNext();) {
        const auto found = it.next();
        QString next;
        if (!found.captured(1).isEmpty()) {
            const QString letter = found.captured(1);
            QStringList parts;
            const auto range = [&](int first, int last) {
                if (first <= last)
                    parts.append(u"[.%1:.%2]"_s.arg(cell(letter, first + 1), cell(letter, last + 1)));
            };
            // Sans la case elle-même, sinon le calcul tourne en rond
            if (letter.at(0).unicode() - u'a' == column) {
                range(0, row - 1);
                range(row + 1, rowCount - 1);
            } else {
                range(0, rowCount - 1);
            }
            next = parts.isEmpty() ? u"0"_s : u"SUM("_s + parts.join(u';') + u')';
        } else if (!found.captured(2).isEmpty()) {
            next = u"SUM([.%1:.%2])"_s.arg(cell(found.captured(2), found.captured(3).toInt()),
                                          cell(found.captured(4), found.captured(5).toInt()));
        } else {
            next = u"[.%1]"_s.arg(cell(found.captured(6), found.captured(7).toInt()));
        }
        result += text.mid(done, found.capturedStart() - done) + next;
        done = found.capturedEnd();
    }
    return u"of:="_s + result + text.mid(done);
}

QString fromOdf(const QString &formula, int row, int column, int rowCount)
{
    if (!formula.startsWith("of:="_L1))
        return {};
    const QString text = formula.mid(4).remove(u' ');
    static const QRegularExpression token(
        u"SUM\\(((?:\\[\\.[A-Z]\\d+(?::\\.[A-Z]\\d+)?\\];?)+)\\)|\\[\\.([A-Z])(\\d+)\\]"_s);
    static const QRegularExpression part(u"\\[\\.([A-Z])(\\d+)(?::\\.([A-Z])(\\d+))?\\]"_s);
    static const QRegularExpression plain(u"^[-+*/().0-9]*$"_s);
    QString result;
    qsizetype done = 0;
    for (auto it = token.globalMatch(text); it.hasNext();) {
        const auto found = it.next();
        const QString between = text.mid(done, found.capturedStart() - done);
        if (!plain.match(between).hasMatch())
            return {};
        QString next;
        if (!found.captured(2).isEmpty()) {
            // La ligne des titres n'a pas de numéro chez nous
            if (found.captured(3).toInt() < 2)
                return {};
            next = found.captured(2).toLower() + QString::number(found.captured(3).toInt() - 1);
        } else {
            QList<QRegularExpressionMatch> ranges;
            for (auto parts = part.globalMatch(found.captured(1)); parts.hasNext();)
                ranges.append(parts.next());
            const QString letter = ranges.first().captured(1);
            QList<bool> covered(rowCount, false);
            bool oneColumn = true;
            // Une case seule est une plage d'une ligne
            const auto lastColumn = [](const QRegularExpressionMatch &range) {
                return range.captured(3).isEmpty() ? range.captured(1) : range.captured(3);
            };
            const auto lastLine = [](const QRegularExpressionMatch &range) {
                return (range.captured(4).isEmpty() ? range.captured(2) : range.captured(4)).toInt();
            };
            for (const auto &range : std::as_const(ranges)) {
                oneColumn = oneColumn && range.captured(1) == letter && lastColumn(range) == letter;
                if (range.captured(2).toInt() < 2)
                    return {};
                for (int r = range.captured(2).toInt() - 2; r <= lastLine(range) - 2 && r < rowCount; ++r)
                    covered[r] = true;
            }
            if (letter.at(0).unicode() - u'A' == column && row >= 0 && row < rowCount)
                covered[row] = !covered[row];
            if (oneColumn && !covered.contains(false)) {
                next = u"somme("_s + letter.toLower() + u')';
            } else if (ranges.size() == 1) {
                const auto &range = ranges.first();
                next = u"somme(%1%2:%3%4)"_s.arg(range.captured(1).toLower())
                           .arg(range.captured(2).toInt() - 1)
                           .arg(lastColumn(range).toLower())
                           .arg(lastLine(range) - 1);
            } else {
                return {};
            }
        }
        result += between + next;
        done = found.capturedEnd();
    }
    if (!plain.match(text.mid(done)).hasMatch())
        return {};
    return u'=' + result + text.mid(done);
}

}
