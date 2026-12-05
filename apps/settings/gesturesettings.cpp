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
    { "swipeUp", "Trois doigts vers le haut", "launcher" },
    { "swipeDown", "Trois doigts vers le bas", "desktop" },
    { "pinchIn", "Pincer avec quatre doigts", "windows" },
    { "pinchOut", "Écarter quatre doigts", "none" },
};

struct Choice {
    const char *id;
    const char *label;
};

const Choice Choices[] = {
    { "none", "Rien" },
    { "launcher", "Ouvrir le lanceur" },
    { "overview", "Vue d'ensemble" },
    { "windows", "Fenêtres du bureau" },
    { "grid", "Tous les bureaux" },
    { "desktop", "Afficher le bureau" },
    { "minimize", "Réduire la fenêtre" },
    { "maximize", "Agrandir la fenêtre" },
    { "close", "Fermer la fenêtre" },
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
            { QStringLiteral("label"), QString::fromUtf8(gesture.label) } });
    return list;
}

QVariantList GestureSettings::choices() const
{
    QVariantList list;
    for (const Choice &choice : Choices)
        list.append(QVariantMap { { QStringLiteral("id"), QString::fromLatin1(choice.id) },
            { QStringLiteral("label"), QString::fromUtf8(choice.label) } });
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
    config->sync();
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
    config->sync();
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
