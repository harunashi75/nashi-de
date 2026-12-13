#include "autospaces.h"

#include <QRegularExpression>

#include <utility>

AutoSpaces::AutoSpaces(Lookup categories, QObject *parent)
    : QObject(parent)
    , m_categories(std::move(categories))
{
}

QString AutoSpaces::family(const QStringList &categories)
{
    const auto has = [&categories](const char *name) {
        return categories.contains(QLatin1String(name));
    };

    // Les outils du système s'ouvrent là où l'on est
    if (has("Settings") || has("FileManager"))
        return {};
    if (has("Game"))
        return QStringLiteral("games");
    if (has("InstantMessaging") || has("Chat"))
        return QStringLiteral("chat");
    if (has("WebBrowser"))
        return QStringLiteral("web");
    if (has("AudioVideo") || has("Audio") || has("Video"))
        return QStringLiteral("media");
    if (has("TerminalEmulator") || has("Development") || has("IDE") || has("TextEditor"))
        return QStringLiteral("work");

    return {};
}

QString AutoSpaces::label(const QString &family)
{
    if (family == QLatin1String("work"))
        return tr("Travail");
    if (family == QLatin1String("web"))
        return tr("Web");
    if (family == QLatin1String("media"))
        return tr("Média");
    if (family == QLatin1String("chat"))
        return tr("Discussion");
    if (family == QLatin1String("games"))
        return tr("Jeux");

    return {};
}

void AutoSpaces::setEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;

    m_enabled = enabled;
    m_pending.clear();
    m_inbound.clear();

    // Ce qui s'est ouvert entre-temps reste en place
    for (const Window &window : std::as_const(m_windows))
        m_known.insert(window.id);
}

QVariantMap AutoSpaces::managed() const
{
    QVariantMap result;

    for (auto it = m_managed.cbegin(); it != m_managed.cend(); ++it) {
        result.insert(it.key(), QVariantMap {
            { QStringLiteral("family"), it->family },
            { QStringLiteral("name"), it->name },
        });
    }

    return result;
}

void AutoSpaces::setManaged(const QVariantMap &managed)
{
    m_managed.clear();

    for (auto it = managed.cbegin(); it != managed.cend(); ++it) {
        const QVariantMap entry = it->toMap();
        const QString family = entry.value(QStringLiteral("family")).toString();
        const QString name = entry.value(QStringLiteral("name")).toString();

        if (!label(family).isEmpty() && !name.isEmpty())
            m_managed.insert(it.key(), { family, name, true });
    }
}

void AutoSpaces::setSpaces(const QStringList &ids, const QStringList &names, int currentIndex)
{
    if (ids.isEmpty() || ids.size() != names.size())
        return;

    const QStringList previous = std::exchange(m_ids, ids);
    m_names = names;
    m_current = currentIndex;

    m_removing.removeIf([&ids](const QString &id) { return !ids.contains(id); });

    bool changed = false;

    for (auto it = m_managed.begin(); it != m_managed.end();) {
        const int index = int(ids.indexOf(it.key()));
        if (index >= 0 && names.at(index) == it->name) {
            it->confirmed = true;
        } else if (index < 0 || it->confirmed) {
            it = m_managed.erase(it);
            changed = true;
            continue;
        }
        ++it;
    }

    // Les espaces demandés sont arrivés : les fenêtres y vont
    for (int i = 0; i < ids.size() && !previous.isEmpty(); ++i) {
        if (previous.contains(ids.at(i)))
            continue;

        for (const QString &family : m_pending.keys()) {
            if (label(family) != names.at(i))
                continue;

            m_managed.insert(ids.at(i), { family, names.at(i), true });
            changed = true;

            for (const QString &window : m_pending.take(family)) {
                m_inbound.insert(window, ids.at(i));
                emit moveRequested(window, ids.at(i));
            }
            break;
        }
    }

    if (changed)
        emit managedChanged();

    removeEmpty();
}

void AutoSpaces::setWindows(const QVariantList &windows)
{
    QList<Window> opened;
    QSet<QString> present;

    m_windows.clear();

    for (const QVariant &value : windows) {
        const QVariantMap map = value.toMap();

        Window window;
        window.id = map.value(QStringLiteral("internalId")).toString();
        window.application = map.value(QStringLiteral("desktopFileName")).toString();
        if (window.application.isEmpty())
            window.application = map.value(QStringLiteral("resourceClass")).toString();
        window.desktops = map.value(QStringLiteral("desktops")).toStringList();

        present.insert(window.id);
        m_windows.append(window);

        // Sans nom d'application, on attend l'instantané suivant
        if (m_known.contains(window.id) || window.application.isEmpty())
            continue;

        m_known.insert(window.id);

        // Dialogues et écrans d'attente ne se rangent pas
        if (m_hasSnapshot && map.value(QStringLiteral("tileable")).toBool())
            opened.append(window);
    }

    m_hasSnapshot = true;

    // Fenêtres fermées ou arrivées à destination
    m_known.intersect(present);
    m_inbound.removeIf([this, &present](const std::pair<const QString &, QString &> &entry) {
        if (!present.contains(entry.first))
            return true;
        for (const Window &window : std::as_const(m_windows)) {
            if (window.id == entry.first)
                return window.desktops.contains(entry.second);
        }
        return true;
    });
    for (auto it = m_pending.begin(); it != m_pending.end(); ++it)
        it->removeIf([&present](const QString &id) { return !present.contains(id); });

    if (m_enabled) {
        for (const Window &window : std::as_const(opened)) {
            // Ouverte ailleurs que sous nos yeux (règle KWin, session
            // restaurée) : sa place est déjà choisie
            if (m_current < 0 || window.desktops != QStringList { m_ids.value(m_current) })
                continue;

            QString application = window.application;
            const QStringList categories = application.startsWith(QLatin1String("steam_app_"))
                ? QStringList { QStringLiteral("Game") }
                : m_categories(application);

            const QString kind = family(categories);
            if (!kind.isEmpty())
                place(window, kind);
        }
    }

    removeEmpty();
}

void AutoSpaces::place(const Window &window, const QString &kind)
{
    const QString here = m_ids.at(m_current);
    const QString name = label(kind);

    // Une seconde fenêtre rejoint la première là où elle est
    for (const Window &other : std::as_const(m_windows)) {
        if (other.id != window.id && other.application == window.application
            && other.desktops.contains(here))
            return;
    }

    const auto current = m_managed.constFind(here);
    if ((current != m_managed.cend() && current->family == kind)
        || m_names.at(m_current).compare(name, Qt::CaseInsensitive) == 0)
        return;

    // Espace libre : il prend le nom de la famille
    if (!isOccupied(here, window.id)
        && (current != m_managed.cend() || isDefaultName(m_names.at(m_current)))) {
        m_managed.insert(here, { kind, name, false });
        emit managedChanged();
        emit renameRequested(m_current, name);
        return;
    }

    // Un espace de la famille existe déjà : le nôtre, ou un espace que
    // l'utilisateur a nommé pareil
    QString target;
    for (const QString &id : std::as_const(m_ids)) {
        const auto it = m_managed.constFind(id);
        if (!m_removing.contains(id) && it != m_managed.cend() && it->family == kind) {
            target = id;
            break;
        }
    }
    for (int i = 0; target.isEmpty() && i < m_ids.size(); ++i) {
        if (!m_removing.contains(m_ids.at(i))
            && m_names.at(i).compare(name, Qt::CaseInsensitive) == 0)
            target = m_ids.at(i);
    }

    if (!target.isEmpty()) {
        m_inbound.insert(window.id, target);
        emit moveRequested(window.id, target);
        return;
    }

    if (m_pending.contains(kind)) {
        m_pending[kind].append(window.id);
    } else if (m_ids.size() < MaxSpaces) {
        m_pending.insert(kind, { window.id });
        emit createRequested(name);
    }
}

// Un espace tenu par Nashi, vide et quitté, est retiré
void AutoSpaces::removeEmpty()
{
    // Un retrait à la fois : les rangs changent ensuite
    if (!m_enabled || !m_hasSnapshot || m_ids.size() < 2 || !m_removing.isEmpty())
        return;

    for (int i = 0; i < m_ids.size(); ++i) {
        const QString &id = m_ids.at(i);

        if (i == m_current || !m_managed.contains(id) || isOccupied(id))
            continue;

        m_removing.insert(id);
        emit removeRequested(i);
        return;
    }
}

bool AutoSpaces::isDefaultName(const QString &name) const
{
    static const QRegularExpression original(
        QStringLiteral("^(Espace|Workspace|Desktop|Bureau)( \\d+)?$"));

    return name.trimmed().isEmpty() || original.match(name.trimmed()).hasMatch();
}

bool AutoSpaces::isOccupied(const QString &desktop, const QString &except) const
{
    for (const Window &window : m_windows) {
        if (window.id != except && window.desktops.contains(desktop))
            return true;
    }

    for (auto it = m_inbound.cbegin(); it != m_inbound.cend(); ++it) {
        if (it.key() != except && it.value() == desktop)
            return true;
    }

    return false;
}
