#include "windowsettings.h"

#include <KConfigGroup>
#include <KSharedConfig>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QStandardPaths>

namespace {

// Effets proposés : clé de l'option -> nom de l'effet et valeur par défaut de KWin
struct Effect
{
    const char *option;
    const char *name;
    bool enabledByDefault;
};

constexpr Effect Effects[] = {
    { "wobbly", "wobblywindows", false },
    { "magiclamp", "magiclamp", false },
    { "blur", "blur", true },
    { "shakecursor", "shakecursor", true },
};

// Coins de l'écran de KWin : 7 = en haut à gauche, 9 = aucun
constexpr int TopLeftCorner = 7;
constexpr int NoCorner = 9;

KSharedConfig::Ptr kwinrc()
{
    // Sans NoGlobals : les valeurs par défaut de la session Nashi
    // (XDG_CONFIG_DIRS) restent lues
    KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("kwinrc"));
    config->reparseConfiguration();
    return config;
}

} // namespace

WindowSettings::WindowSettings(QObject *parent)
    : QObject(parent)
{
    findSwitchers();
    load();
}

void WindowSettings::findSwitchers()
{
    QMap<QString, QString> found;
    const QStringList roots = QStandardPaths::locateAll(QStandardPaths::GenericDataLocation,
        QStringLiteral("kwin/tabbox"), QStandardPaths::LocateDirectory);
    const QString language = QLocale().name().section(QLatin1Char('_'), 0, 0);
    for (const QString &root : roots) {
        const auto ids = QDir(root).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString &id : ids) {
            if (found.contains(id))
                continue;
            QFile metadata(root + QLatin1Char('/') + id + QStringLiteral("/metadata.json"));
            if (!metadata.open(QIODevice::ReadOnly))
                continue;
            const QJsonObject plugin = QJsonDocument::fromJson(metadata.readAll()).object().value(QLatin1String("KPlugin")).toObject();
            QString name = plugin.value(QStringLiteral("Name[%1]").arg(language)).toString();
            if (name.isEmpty())
                name = plugin.value(QLatin1String("Name")).toString(id);
            found.insert(id, name);
        }
    }

    // Celui de Nashi d'abord : les autres dépendent de Plasma
    if (found.contains(QStringLiteral("nashi")))
        m_switchers.append(QVariantMap { { QStringLiteral("id"), QStringLiteral("nashi") },
            { QStringLiteral("label"), QStringLiteral("Nashi (vignettes)") } });
    for (auto it = found.cbegin(); it != found.cend(); ++it) {
        if (it.key() != QLatin1String("nashi"))
            m_switchers.append(QVariantMap { { QStringLiteral("id"), it.key() }, { QStringLiteral("label"), it.value() } });
    }
}

void WindowSettings::load()
{
    const KSharedConfig::Ptr config = kwinrc();
    const KConfigGroup tabBox = config->group(QStringLiteral("TabBox"));
    const KConfigGroup windows = config->group(QStringLiteral("Windows"));
    const KConfigGroup plugins = config->group(QStringLiteral("Plugins"));

    QVariantMap options;
    options.insert(QStringLiteral("switcher"), tabBox.readEntry("LayoutName", QStringLiteral("thumbnail_grid")));
    // DesktopMode : 1 = bureau courant, 0 = tous les bureaux
    options.insert(QStringLiteral("allDesktops"), tabBox.readEntry("DesktopMode", 1) == 0);
    // ApplicationsMode : 1 = une seule fenêtre par application
    options.insert(QStringLiteral("onePerApp"), tabBox.readEntry("ApplicationsMode", 0) == 1);
    options.insert(QStringLiteral("edgeMaximize"), windows.readEntry("ElectricBorderMaximize", true));
    options.insert(QStringLiteral("edgeTiling"), windows.readEntry("ElectricBorderTiling", true));
    options.insert(QStringLiteral("hotCorner"),
        config->group(QStringLiteral("Effect-overview")).readEntry("BorderActivate", TopLeftCorner) == TopLeftCorner);
    for (const Effect &effect : Effects) {
        options.insert(QLatin1String(effect.option),
            plugins.readEntry(QStringLiteral("%1Enabled").arg(QLatin1String(effect.name)), effect.enabledByDefault));
    }
    m_options = options;
    emit optionsChanged();
}

void WindowSettings::setOption(const QString &key, const QVariant &value)
{
    if (!m_options.contains(key) || m_options.value(key) == value)
        return;

    KSharedConfig::Ptr config = kwinrc();
    const bool on = value.toBool();
    const auto write = [&config](const QString &group, const char *entry, const QVariant &data) {
        config->group(group).writeEntry(entry, data, KConfig::Notify);
    };

    if (key == QLatin1String("switcher"))
        write(QStringLiteral("TabBox"), "LayoutName", value.toString());
    else if (key == QLatin1String("allDesktops"))
        write(QStringLiteral("TabBox"), "DesktopMode", on ? 0 : 1);
    else if (key == QLatin1String("onePerApp"))
        write(QStringLiteral("TabBox"), "ApplicationsMode", on ? 1 : 0);
    else if (key == QLatin1String("edgeMaximize"))
        write(QStringLiteral("Windows"), "ElectricBorderMaximize", on);
    else if (key == QLatin1String("edgeTiling"))
        write(QStringLiteral("Windows"), "ElectricBorderTiling", on);
    else if (key == QLatin1String("hotCorner"))
        write(QStringLiteral("Effect-overview"), "BorderActivate", on ? TopLeftCorner : NoCorner);

    QStringList unload;
    QStringList loadNow;
    for (const Effect &effect : Effects) {
        if (key != QLatin1String(effect.option))
            continue;
        const QString name = QLatin1String(effect.name);
        write(QStringLiteral("Plugins"), QStringLiteral("%1Enabled").arg(name).toUtf8().constData(), on);
        (on ? loadNow : unload).append(name);
        // Réduction des fenêtres : la lampe magique remplace « squash »
        if (key == QLatin1String("magiclamp")) {
            write(QStringLiteral("Plugins"), "squashEnabled", !on);
            (on ? unload : loadNow).append(QStringLiteral("squash"));
        }
    }
    config->sync();

    if (m_applyToKWin) {
        for (const QString &effect : std::as_const(unload))
            toggleEffect(effect, false);
        for (const QString &effect : std::as_const(loadNow))
            toggleEffect(effect, true);
        reconfigure();
    }
    load();
}

void WindowSettings::toggleEffect(const QString &effect, bool enabled) const
{
    QDBusMessage message = QDBusMessage::createMethodCall(QStringLiteral("org.kde.KWin"),
        QStringLiteral("/Effects"), QStringLiteral("org.kde.kwin.Effects"),
        enabled ? QStringLiteral("loadEffect") : QStringLiteral("unloadEffect"));
    message << effect;
    QDBusConnection::sessionBus().asyncCall(message);
}

void WindowSettings::reconfigure() const
{
    QDBusConnection::sessionBus().asyncCall(QDBusMessage::createMethodCall(QStringLiteral("org.kde.KWin"),
        QStringLiteral("/KWin"), QStringLiteral("org.kde.KWin"), QStringLiteral("reconfigure")));
}
