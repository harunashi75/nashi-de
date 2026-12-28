#include "spatialcontroller.h"

#include <QSet>
#include <QVariantMap>

#include <algorithm>
#include <utility>

namespace Spatial
{
namespace
{
// Marge autour et entre les surfaces
constexpr int Gap = 12;
// Demandes répétées à une fenêtre qui s'est agrandie et ne bouge pas
constexpr int MaxRetries = 20;

QRect geometryOf(const QVariantMap &window)
{
    return QRect(window.value(QStringLiteral("x")).toInt(),
                 window.value(QStringLiteral("y")).toInt(),
                 window.value(QStringLiteral("width")).toInt(),
                 window.value(QStringLiteral("height")).toInt());
}

// KWin peut arrondir d'un pixel selon l'échelle de l'écran
bool near(const QRect &a, const QRect &b)
{
    return qAbs(a.x() - b.x()) <= 2 && qAbs(a.y() - b.y()) <= 2
        && qAbs(a.width() - b.width()) <= 2 && qAbs(a.height() - b.height()) <= 2;
}
}

void Controller::setEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;

    m_enabled = enabled;

    if (enabled) {
        apply(true);
        return;
    }

    for (auto it = m_windows.cbegin(); it != m_windows.cend(); ++it) {
        if (m_bordered.contains(it.key()))
            emit releaseRequested(it.key());
        if (!it->target.isNull() && !it->original.isEmpty())
            m_pending.insert(it.key(), it->original);
    }

    m_windows.clear();
    m_spaces.clear();
    m_focusOnRestore.clear();
    publishStates();
    giveBack();
}

void Controller::giveBack()
{
    QHash<QString, QRect> waiting;

    for (const QVariant &entry : std::as_const(m_snapshot)) {
        const QVariantMap window = entry.toMap();
        const QString id = window.value(QStringLiteral("internalId")).toString();
        const auto place = m_pending.constFind(id);
        if (place == m_pending.constEnd())
            continue;

        if (window.value(QStringLiteral("minimized")).toBool())
            waiting.insert(id, *place);
        else
            emit placementRequested(id, *place);
    }

    // Les fenêtres fermées entre-temps sont oubliées
    m_pending = waiting;
}

Space *Controller::spaceOf(const QString &window)
{
    const auto known = m_windows.constFind(window);
    return known == m_windows.constEnd() ? nullptr : &m_spaces[known->space];
}

QString Controller::activeSurface() const
{
    for (const QVariant &entry : m_snapshot) {
        const QVariantMap window = entry.toMap();
        if (window.value(QStringLiteral("active")).toBool()) {
            const QString id = window.value(QStringLiteral("internalId")).toString();
            return m_windows.contains(id) ? id : QString();
        }
    }
    return {};
}

void Controller::toggleFocus(const QString &window)
{
    Space *space = spaceOf(window);
    if (!space)
        return;

    if (space->focused() == window) {
        space->coexist();
    } else if (space->isDormant(window)) {
        // KWin doit d'abord la rendre : le Focus attend son retour
        m_focusOnRestore = window;
        emit restoreRequested(window);
        return;
    } else {
        space->focus(window);
    }

    apply();
}

bool Controller::changePriority(const QString &window, int step)
{
    Space *space = spaceOf(window);
    if (!space)
        return false;

    const int before = space->priority(window);
    if (!space->setPriority(window, before + step) || space->priority(window) == before)
        return false;

    apply();
    return true;
}

bool Controller::toggleLock(const QString &window)
{
    Space *space = spaceOf(window);
    if (!space)
        return false;

    space->setLocked(!space->isLocked());
    publishStates();
    return true;
}

bool Controller::isLocked(const QString &window) const
{
    const auto known = m_windows.constFind(window);
    return known != m_windows.constEnd() && m_spaces.value(known->space).isLocked();
}

bool Controller::command(const QString &action, const QString &window)
{
    if (!m_enabled)
        return false;

    if (action == QLatin1String("coexist") || action == QLatin1String("lock")
        || action == QLatin1String("unlock")) {
        for (Space &space : m_spaces) {
            if (action == QLatin1String("coexist"))
                space.coexist();
            else
                space.setLocked(action == QLatin1String("lock"));
        }
        apply();
        return true;
    }

    Space *space = spaceOf(window);
    if (!space)
        return false;

    if (action == QLatin1String("focus")) {
        if (space->focused() != window)
            toggleFocus(window);
        return true;
    }
    if (action == QLatin1String("larger") || action == QLatin1String("smaller"))
        return changePriority(window, action == QLatin1String("larger") ? 1 : -1);
    if (action == QLatin1String("left") || action == QLatin1String("right")) {
        if (!space->moveTo(window, action == QLatin1String("left")))
            return false;
        apply();
        return true;
    }
    return false;
}

void Controller::publishStates()
{
    QVariantMap states;

    for (auto it = m_windows.cbegin(); it != m_windows.cend(); ++it) {
        const Space space = m_spaces.value(it->space);
        const QString state = space.isDormant(it.key()) ? QStringLiteral("dormant")
            : space.focused() == it.key() ? QStringLiteral("focus")
            : QStringLiteral("coexist");
        states.insert(it.key(), QVariantMap {
            { QStringLiteral("state"), state },
            { QStringLiteral("locked"), space.isLocked() },
        });
    }

    if (states == m_states)
        return;

    m_states = states;
    emit statesChanged(states);
}

void Controller::setWindows(const QVariantList &windows)
{
    m_snapshot = windows;
    // Au premier instantané, tout était déjà ouvert
    const bool alreadyOpen = !std::exchange(m_received, true);

    if (m_enabled)
        apply(alreadyOpen);
    else if (!m_pending.isEmpty())
        giveBack();
}

void Controller::apply(bool alreadyOpen)
{
    QSet<QString> present;
    QHash<QString, QRect> areas;
    QVariantList entries = m_snapshot;
    QString active;

    // La fenêtre active d'abord : à l'activation de Spatial, c'est elle
    // qui devient la surface principale
    for (qsizetype i = 0; i < entries.size(); ++i) {
        if (entries[i].toMap().value(QStringLiteral("active")).toBool()) {
            active = entries[i].toMap().value(QStringLiteral("internalId")).toString();
            entries.move(i, 0);
            break;
        }
    }

    for (const QVariant &entry : std::as_const(entries)) {
        const QVariantMap window = entry.toMap();
        const QString id = window.value(QStringLiteral("internalId")).toString();
        const QStringList desktops = window.value(QStringLiteral("desktops")).toStringList();
        const QRect area = window.value(QStringLiteral("area")).toRect();

        // Mode traditionnel : dialogues, tailles fixes, fenêtres
        // présentes sur tous les espaces
        if (!window.value(QStringLiteral("tileable")).toBool()
            || desktops.size() != 1 || area.isEmpty())
            continue;

        const QString key = window.value(QStringLiteral("screen")).toString()
            + QLatin1Char('\n') + desktops.first();
        areas.insert(key, area);
        present.insert(id);

        const bool isNew = !m_windows.contains(id);
        if (isNew && !window.value(QStringLiteral("noBorder")).toBool())
            m_bordered.insert(id);
        if (m_bordered.contains(id) && !window.value(QStringLiteral("noBorder")).toBool())
            emit bareRequested(id);

        Window &known = m_windows[id];
        if (known.original.isNull()) {
            // Réactivé avant d'avoir pu la rendre : on garde sa vraie place
            known.original = m_pending.contains(id) ? m_pending.take(id) : geometryOf(window);
        }

        if (known.space != key) {
            if (!known.space.isEmpty())
                m_spaces[known.space].remove(id);
            known.space = key;
        }

        Space &space = m_spaces[key];
        space.add(id, window.value(QStringLiteral("minimum")).toSize());

        const bool minimized = window.value(QStringLiteral("minimized")).toBool();
        if (minimized)
            space.setDormant(id);
        else if (space.isDormant(id))
            space.restore(id);

        // Agrandie (Meta+↑) : sous Spatial, c'est le Focus. Mais une
        // application qui s'ouvre agrandie, ou s'agrandit seule une fois son
        // fichier chargé (LibreOffice), n'a pas été agrandie par l'utilisateur :
        // elle prend sa place parmi les autres, qui lui retire cet état
        const bool maximized = window.value(QStringLiteral("maximized")).toBool();
        if (isNew && !alreadyOpen)
            known.opened.start();
        const bool opening = known.opened.isValid() && !known.opened.hasExpired(m_openingTime);
        if (!maximized) {
            known.selfMaximized = false;
            known.retries = 0;
        } else if (isNew ? !alreadyOpen : opening && !known.wasMaximized) {
            known.selfMaximized = true;
        }
        known.wasMaximized = maximized;
        if (!minimized && maximized && !known.selfMaximized)
            space.focus(id);

        if (!minimized && m_focusOnRestore == id) {
            m_focusOnRestore.clear();
            space.focus(id);
        }
    }

    for (auto it = m_windows.begin(); it != m_windows.end();) {
        if (present.contains(it.key())) {
            ++it;
            continue;
        }
        m_spaces[it->space].remove(it.key());
        // Toujours ouverte (dialogue, plusieurs espaces) : barre rendue
        const bool open = std::any_of(m_snapshot.cbegin(), m_snapshot.cend(), [&it](const QVariant &entry) {
            return entry.toMap().value(QStringLiteral("internalId")).toString() == it.key();
        });
        if (open && m_bordered.contains(it.key()))
            emit releaseRequested(it.key());
        it = m_windows.erase(it);
    }

    // En Focus, passer à une autre fenêtre (Alt+Tab) déplace le Focus
    if (const auto known = m_windows.constFind(active); known != m_windows.constEnd()) {
        Space &space = m_spaces[known->space];
        if (!space.focused().isEmpty() && space.focused() != active && !space.isDormant(active))
            space.focus(active);
    }

    QHash<QString, QVariantMap> byId;
    for (const QVariant &entry : std::as_const(entries))
        byId.insert(entry.toMap().value(QStringLiteral("internalId")).toString(), entry.toMap());

    bool moved = false;

    for (auto it = areas.cbegin(); it != areas.cend(); ++it) {
        const QRect area = it->adjusted(Gap, Gap, -Gap, -Gap);

        for (const Placement &placement : m_spaces[it.key()].arrange(area, Gap).placed) {
            const QVariantMap window = byId.value(placement.id);
            if (window.value(QStringLiteral("fullScreen")).toBool())
                continue;

            Window &known = m_windows[placement.id];
            const QRect current = geometryOf(window);

            // Redemander seulement si la cible change ou si la fenêtre a
            // bougé : une application qui refuse la taille ne boucle pas
            const bool wanted = known.target != placement.rect
                || (!near(current, placement.rect) && current != known.seen);
            known.seen = current;
            known.target = placement.rect;

            if (!wanted || near(current, placement.rect)) {
                // LibreOffice (GTK) ignore la demande tant qu'il charge un
                // fichier, et reste agrandi : redemander quand il change, sans
                // redemander d'instantané, et pas sans fin
                if (known.selfMaximized && known.retries < MaxRetries) {
                    ++known.retries;
                    emit placementRequested(placement.id, placement.rect);
                }
                continue;
            }

            emit placementRequested(placement.id, placement.rect);
            moved = true;
        }
    }

    publishStates();

    if (moved)
        emit syncRequested();
}
}
