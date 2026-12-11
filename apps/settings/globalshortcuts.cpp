#include "globalshortcuts.h"
#include "collation.h"

#include <KGlobalAccel>
#include <KGlobalShortcutInfo>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusReply>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

// Raccourci personnel du lanceur : réglé par sa propre ligne, et le shell
// réécrirait toute autre valeur
constexpr auto ShellComponent = "nashi-desktop";
constexpr auto ShellLauncherAction = "toggle-launcher";

QDBusMessage call(const QString &path, const QString &interface, const QString &method,
    const QVariantList &arguments = {})
{
    QDBusMessage message = QDBusMessage::createMethodCall(u"org.kde.kglobalaccel"_s, path, interface, method);
    message.setArguments(arguments);
    return QDBusConnection::sessionBus().call(message, QDBus::Block, 3000);
}

QDBusMessage daemon(const QString &method, const QVariantList &arguments = {})
{
    return call(u"/kglobalaccel"_s, u"org.kde.KGlobalAccel"_s, method, arguments);
}

QList<QKeySequence> withoutEmpty(QList<QKeySequence> keys)
{
    keys.removeIf([](const QKeySequence &key) { return key.isEmpty(); });
    return keys;
}

QString keysText(const QList<QKeySequence> &keys)
{
    QStringList texts;
    for (const QKeySequence &key : keys)
        texts.append(key.toString(QKeySequence::NativeText));
    return texts.join(u" ou "_s);
}

} // namespace

GlobalShortcuts::GlobalShortcuts(QObject *parent)
    : QObject(parent)
{
    qDBusRegisterMetaType<QKeySequence>();
    qDBusRegisterMetaType<QList<QKeySequence>>();
    qDBusRegisterMetaType<KGlobalShortcutInfo>();
    qDBusRegisterMetaType<QList<KGlobalShortcutInfo>>();
    qDBusRegisterMetaType<QList<QStringList>>();
    qDBusRegisterMetaType<KGlobalAccel::MatchType>();
    reload();
}

void GlobalShortcuts::reload()
{
    const QDBusReply<QList<QStringList>> reply = daemon(u"allMainComponents"_s);
    if (!reply.isValid()) {
        emit failed(tr("Le service des raccourcis globaux ne répond pas."));
        return;
    }

    m_components.clear();
    bool found = false;
    const QList<QStringList> components = reply.value();
    for (const QStringList &names : components) {
        if (names.size() < 2)
            continue;
        const QVariantMap entry { { u"id"_s, names.at(0) }, { u"label"_s, names.at(1) } };
        found = found || names.at(0) == m_component;
        // KWin et Nashi en tête, les applications ensuite
        if (names.at(0) == u"kwin"_s)
            m_components.prepend(entry);
        else
            m_components.append(entry);
    }
    if (!found) {
        m_component = m_components.isEmpty() ? QString() : m_components.first().toMap().value(u"id"_s).toString();
        emit componentChanged();
    }
    emit componentsChanged();
    loadActions();
}

QString GlobalShortcuts::keysFor(const QString &component, const QString &action) const
{
    return keysText(withoutEmpty(KGlobalAccel::self()->globalShortcut(component, action)));
}

void GlobalShortcuts::setComponent(const QString &component)
{
    if (component == m_component)
        return;
    m_component = component;
    emit componentChanged();
    loadActions();
}

void GlobalShortcuts::loadActions()
{
    m_actions.clear();
    const QDBusReply<QDBusObjectPath> path = daemon(u"getComponent"_s, { m_component });
    if (path.isValid()) {
        const QDBusReply<QList<KGlobalShortcutInfo>> infos =
            call(path.value().path(), u"org.kde.kglobalaccel.Component"_s, u"allShortcutInfos"_s);
        if (infos.isValid()) {
            const QList<KGlobalShortcutInfo> list = infos.value();
            for (const KGlobalShortcutInfo &info : list) {
                if (m_component == QLatin1String(ShellComponent) && info.uniqueName() == QLatin1String(ShellLauncherAction))
                    continue;
                m_actions.append({ info.uniqueName(), info.friendlyName(), info.componentFriendlyName(),
                    withoutEmpty(info.keys()), withoutEmpty(info.defaultKeys()) });
            }
        }
    }
    std::sort(m_actions.begin(), m_actions.end(), [](const Action &a, const Action &b) {
        return Nashi::compareNames(a.label, b.label) < 0;
    });
    emit actionsChanged();
}

QVariantList GlobalShortcuts::actions() const
{
    QVariantList list;
    for (const Action &action : m_actions)
        list.append(QVariantMap { { u"id"_s, action.id }, { u"label"_s, action.label },
            { u"keys"_s, keysText(action.keys) }, { u"custom"_s, action.keys != action.defaultKeys } });
    return list;
}

void GlobalShortcuts::assign(const QString &action, const QString &sequence)
{
    const QKeySequence key(sequence, QKeySequence::PortableText);
    if (!sequence.isEmpty() && key.isEmpty())
        return;
    apply(action, key.isEmpty() ? QList<QKeySequence> {} : QList<QKeySequence> { key });
}

void GlobalShortcuts::restoreDefault(const QString &action)
{
    for (const Action &known : std::as_const(m_actions)) {
        if (known.id == action) {
            apply(action, known.defaultKeys);
            return;
        }
    }
}

void GlobalShortcuts::apply(const QString &action, const QList<QKeySequence> &keys)
{
    const auto found = std::find_if(m_actions.cbegin(), m_actions.cend(),
        [&action](const Action &known) { return known.id == action; });
    if (found == m_actions.cend())
        return;

    for (const QKeySequence &key : keys) {
        const QDBusReply<QList<KGlobalShortcutInfo>> owners =
            daemon(u"globalShortcutsByKey"_s, { QVariant::fromValue(key), QVariant::fromValue(KGlobalAccel::Equal) });
        if (!owners.isValid()) {
            emit failed(tr("Impossible de vérifier si ces touches sont libres."));
            return;
        }
        const QList<KGlobalShortcutInfo> list = owners.value();
        for (const KGlobalShortcutInfo &owner : list) {
            if (owner.componentUniqueName() == m_component && owner.uniqueName() == action)
                continue;
            emit failed(tr("« %1 » est déjà utilisé par : %2 — %3.").arg(key.toString(QKeySequence::NativeText),
                owner.friendlyName(), owner.componentFriendlyName()));
            return;
        }
    }

    const QStringList actionId { m_component, found->id, found->componentLabel, found->label };
    const QDBusMessage reply = daemon(u"setForeignShortcutKeys"_s, { actionId, QVariant::fromValue(keys) });
    if (reply.type() == QDBusMessage::ErrorMessage)
        emit failed(tr("Le raccourci n’a pas pu être enregistré."));
    // Relu : l'affichage montre ce que le service a retenu
    loadActions();
}
