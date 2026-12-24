#include "gesturesettings.h"

#include <KConfigGroup>
#include <KSharedConfig>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>

namespace {

constexpr auto PluginKey = "nashi-gesturesEnabled";
constexpr auto ScriptGroup = "Script-nashi-gestures";

struct Gesture {
    const char *id;
    const char *label;
    const char *fallback; // identique à kwin/scripts/nashi-gestures
};

const Gesture Gestures[] = {
    { "swipeUp", QT_TRANSLATE_NOOP("GestureSettings", "Trois doigts vers le haut"), "launcher" },
    { "swipeDown", QT_TRANSLATE_NOOP("GestureSettings", "Trois doigts vers le bas"), "desktop" },
    { "pinchIn", QT_TRANSLATE_NOOP("GestureSettings", "Pincer avec quatre doigts"), "windows" },
    { "pinchOut", QT_TRANSLATE_NOOP("GestureSettings", "Écarter quatre doigts"), "none" },
};

struct Choice {
    const char *id;
    const char *label;
};

const Choice Choices[] = {
    { "none", QT_TRANSLATE_NOOP("GestureSettings", "Rien") },
    { "launcher", QT_TRANSLATE_NOOP("GestureSettings", "Ouvrir la ligne") },
    { "overview", QT_TRANSLATE_NOOP("GestureSettings", "Vue d'ensemble") },
    { "windows", QT_TRANSLATE_NOOP("GestureSettings", "Fenêtres du bureau") },
    { "grid", QT_TRANSLATE_NOOP("GestureSettings", "Tous les bureaux") },
    { "desktop", QT_TRANSLATE_NOOP("GestureSettings", "Afficher le bureau") },
    { "minimize", QT_TRANSLATE_NOOP("GestureSettings", "Réduire la fenêtre") },
    { "maximize", QT_TRANSLATE_NOOP("GestureSettings", "Agrandir la fenêtre") },
    { "close", QT_TRANSLATE_NOOP("GestureSettings", "Fermer la fenêtre") },
};

bool knownChoice(const QString &id)
{
    for (const Choice &choice : Choices) {
        if (id == QLatin1String(choice.id))
            return true;
    }
    return false;
}

const Gesture *findGesture(const QString &id)
{
    for (const Gesture &gesture : Gestures) {
        if (id == QLatin1String(gesture.id))
            return &gesture;
    }
    return nullptr;
}

KSharedConfig::Ptr kwinrc()
{
    // Sans NoGlobals : les valeurs par défaut de la session Nashi
    // (XDG_CONFIG_DIRS) restent lues
    KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("kwinrc"));
    config->reparseConfiguration();
    return config;
}

} // namespace

GestureSettings::GestureSettings(QObject *parent)
    : QObject(parent)
{
    load();
}

QVariantList GestureSettings::gestures() const
{
    QVariantList list;
    for (const Gesture &gesture : Gestures)
        list.append(QVariantMap { { QStringLiteral("id"), QString::fromLatin1(gesture.id) },
            { QStringLiteral("label"), tr(gesture.label) } });
    return list;
}

QVariantList GestureSettings::choices() const
{
    QVariantList list;
    for (const Choice &choice : Choices)
        list.append(QVariantMap { { QStringLiteral("id"), QString::fromLatin1(choice.id) },
            { QStringLiteral("label"), tr(choice.label) } });
    return list;
}

void GestureSettings::load()
{
    const KSharedConfig::Ptr config = kwinrc();
    m_enabled = config->group(QStringLiteral("Plugins")).readEntry(PluginKey, true);
    const KConfigGroup group = config->group(QString::fromLatin1(ScriptGroup));
    m_actions.clear();
    for (const Gesture &gesture : Gestures) {
        QString action = group.readEntry(gesture.id, QString::fromLatin1(gesture.fallback));
        if (!knownChoice(action))
            action = QString::fromLatin1(gesture.fallback);
        m_actions.insert(QString::fromLatin1(gesture.id), action);
    }
}

void GestureSettings::setEnabled(bool enabled)
{
    if (enabled == m_enabled)
        return;
    KSharedConfig::Ptr config = kwinrc();
    config->group(QStringLiteral("Plugins")).writeEntry(PluginKey, enabled, KConfig::Notify);
    config->syncNow();
    m_enabled = enabled;
    emit changed();
    // KWin charge ou retire le script en relisant sa configuration
    reconfigure();
}

void GestureSettings::setAction(const QString &gesture, const QString &action)
{
    if (!findGesture(gesture) || !knownChoice(action) || m_actions.value(gesture) == action)
        return;
    KSharedConfig::Ptr config = kwinrc();
    config->group(QString::fromLatin1(ScriptGroup)).writeEntry(gesture, action, KConfig::Notify);
    config->syncNow();
    m_actions.insert(gesture, action);
    emit changed();
    // Le script relit l'action à chaque geste : KWin doit juste avoir
    // relu kwinrc
    reconfigure();
}

void GestureSettings::reconfigure() const
{
    if (!m_applyToKWin)
        return;
    QDBusConnection::sessionBus().asyncCall(QDBusMessage::createMethodCall(QStringLiteral("org.kde.KWin"),
        QStringLiteral("/KWin"), QStringLiteral("org.kde.KWin"), QStringLiteral("reconfigure")));
}
