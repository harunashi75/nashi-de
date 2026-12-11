#include "spatiallogic.h"

#include <algorithm>
#include <cmath>
#include <optional>

namespace Spatial
{
namespace
{
struct Part
{
    int weight;
    int minimum;
};

struct Span
{
    int start;
    int length;
};

int weight(const Surface &surface)
{
    return 4 + surface.priority;
}

// Partage une longueur selon les poids, sans descendre sous les minimums.
// Rien si les minimums ne tiennent pas.
std::optional<QList<Span>> split(int start, int length, const QList<Part> &parts, int gap)
{
    const qsizetype count = parts.size();
    int left = length - gap * int(count - 1);

    QList<int> lengths(count, -1);
    int weights = 0;
    for (const Part &part : parts)
        weights += part.weight;

    // Les parts trop petites sont fixées à leur minimum, puis le reste
    // est repartagé
    for (qsizetype i = 0; i < count; ++i) {
        if (lengths[i] < 0 && left * parts[i].weight < parts[i].minimum * weights) {
            lengths[i] = parts[i].minimum;
            left -= parts[i].minimum;
            weights -= parts[i].weight;
            i = -1;
        }
    }

    if (left < 0)
        return std::nullopt;

    QList<Span> spans;
    for (qsizetype i = 0; i < count; ++i) {
        int size = lengths[i];
        if (size < 0) {
            // La dernière part libre prend le reste de la division
            size = left * parts[i].weight / weights;
            left -= size;
            weights -= parts[i].weight;
        }
        if (size <= 0)
            return std::nullopt;
        spans.append({ start, size });
        start += size + gap;
    }

    return spans;
}

// Colonnes de surfaces : 1, côte à côte, principale + deux, puis grille
QList<QList<qsizetype>> columnsFor(qsizetype count)
{
    if (count == 3)
        return { { 0 }, { 1, 2 } };

    const qsizetype width = qsizetype(std::ceil(std::sqrt(double(count))));
    QList<QList<qsizetype>> columns(width);
    for (qsizetype i = 0; i < count; ++i)
        columns[i % width].append(i);
    return columns;
}

std::optional<QList<Placement>> place(const QList<Surface> &surfaces,
    const QList<QList<qsizetype>> &columns, const QRect &area, int gap)
{
    QList<Part> widths;
    for (const QList<qsizetype> &column : columns) {
        Part part { 0, 0 };
        for (qsizetype i : column) {
            part.weight += weight(surfaces[i]);
            part.minimum = std::max(part.minimum, surfaces[i].minimum.width());
        }
        // Moyenne de la colonne ; la surface principale de trois compte
        // une fois et demie (60 % de la largeur)
        part.weight = part.weight * 2 / int(column.size());
        if (surfaces.size() == 3 && columns.size() == 2 && column.first() == 0)
            part.weight = part.weight * 3 / 2;
        widths.append(part);
    }

    const auto x = split(area.x(), area.width(), widths, gap);
    if (!x)
        return std::nullopt;

    QList<Placement> placed(surfaces.size());
    for (qsizetype c = 0; c < columns.size(); ++c) {
        QList<Part> heights;
        for (qsizetype i : columns[c])
            heights.append({ weight(surfaces[i]), std::max(0, surfaces[i].minimum.height()) });

        const auto y = split(area.y(), area.height(), heights, gap);
        if (!y)
            return std::nullopt;

        for (qsizetype r = 0; r < columns[c].size(); ++r) {
            const qsizetype i = columns[c][r];
            placed[i] = { surfaces[i].id,
                          QRect((*x)[c].start, (*y)[r].start, (*x)[c].length, (*y)[r].length) };
        }
    }

    return placed;
}
}

qsizetype Space::indexOf(const QString &id) const
{
    for (qsizetype i = 0; i < m_surfaces.size(); ++i) {
        if (m_surfaces[i].id == id)
            return i;
    }
    return -1;
}

void Space::add(const QString &id, const QSize &minimum)
{
    if (id.isEmpty() || contains(id))
        return;

    m_surfaces.append({ id, minimum });
    m_latest = id;
    m_focused.clear();
}

void Space::remove(const QString &id)
{
    const qsizetype index = indexOf(id);
    if (index < 0)
        return;

    m_surfaces.removeAt(index);
    if (m_focused == id)
        m_focused.clear();
}

bool Space::contains(const QString &id) const
{
    return indexOf(id) >= 0;
}

bool Space::isDormant(const QString &id) const
{
    const qsizetype index = indexOf(id);
    return index >= 0 && m_surfaces[index].dormant;
}

int Space::priority(const QString &id) const
{
    const qsizetype index = indexOf(id);
    return index < 0 ? 0 : m_surfaces[index].priority;
}

bool Space::focus(const QString &id)
{
    if (!restore(id))
        return false;

    m_focused = id;
    return true;
}

bool Space::setDormant(const QString &id)
{
    const qsizetype index = indexOf(id);
    if (index < 0)
        return false;

    m_surfaces[index].dormant = true;
    if (m_focused == id)
        m_focused.clear();
    return true;
}

bool Space::restore(const QString &id)
{
    const qsizetype index = indexOf(id);
    if (index < 0)
        return false;

    m_surfaces[index].dormant = false;
    m_latest = id;
    if (m_focused != id)
        m_focused.clear();
    return true;
}

bool Space::setPriority(const QString &id, int priority)
{
    const qsizetype index = indexOf(id);
    if (index < 0 || m_locked)
        return false;

    m_surfaces[index].priority = std::clamp(priority, MinPriority, MaxPriority);
    std::stable_sort(m_surfaces.begin(), m_surfaces.end(),
        [](const Surface &a, const Surface &b) { return a.priority > b.priority; });
    return true;
}

bool Space::moveTo(const QString &id, bool first)
{
    const qsizetype index = indexOf(id);
    if (index < 0 || m_locked)
        return false;

    m_surfaces.move(index, first ? 0 : m_surfaces.size() - 1);
    return true;
}

Arrangement Space::arrange(const QRect &area, int gap) const
{
    Arrangement result;

    QList<Surface> awake;
    for (const Surface &surface : m_surfaces) {
        if (surface.dormant)
            continue;
        if (m_focused.isEmpty() || surface.id == m_focused)
            awake.append(surface);
        else
            result.hidden.append(surface.id);
    }

    while (awake.size() > 1) {
        auto placed = place(awake, columnsFor(awake.size()), area, gap);

        // Trop hautes pour être empilées : une colonne chacune
        if (!placed) {
            QList<QList<qsizetype>> row;
            for (qsizetype i = 0; i < awake.size(); ++i)
                row.append(QList<qsizetype> { i });
            placed = place(awake, row, area, gap);
        }

        if (placed) {
            result.placed = *placed;
            return result;
        }

        // Pas assez de place : la moins importante s'efface
        qsizetype index = awake.size() - 1;
        if (awake[index].id == m_latest)
            --index;
        result.hidden.append(awake.takeAt(index).id);
    }

    // Seule, elle prend tout, même si elle demande davantage
    if (!awake.isEmpty())
        result.placed = { { awake.first().id, area } };

    return result;
}
}
