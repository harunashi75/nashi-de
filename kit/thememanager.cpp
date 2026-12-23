#include "thememanager.h"

#include "colorscheme.h"
#include "firefoxtheme.h"
#include "gtktheme.h"

#include <KConfig>
#include <KConfigGroup>

#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QSettings>
#include <QStandardPaths>
#include <QTime>
#include <QUrl>

namespace {

void writePreference(const QString &key, const QVariant &value)
{
    QSettings settings(QStringLiteral("Nashi"), QStringLiteral("NashiDesktop"));
    settings.setValue(key, value);
    settings.sync();
}

// Les fonds unis et dégradés d'avant n'existent plus : ce qui n'est ni une
// image ni Nashi Flow redevient Nashi Flow
QString knownWallpaper(const QString &value)
{
    if (value == QStringLiteral("nashi") || value.startsWith(QStringLiteral("color:"))
            || value.startsWith(QStringLiteral("gradient:")))
        return {};
    return value;
}

}

ThemeManager::ThemeManager(QObject *parent)
    : QObject(parent)
{
    loadSettings();
    updateEffectiveTheme();
    watchSettings();

    // Vérifié chaque minute : suit aussi un réveil après une veille ou un
    // changement d'heure du système
    connect(&m_clock, &QTimer::timeout, this, [this] {
        if (m_mode == QStringLiteral("auto"))
            updateEffectiveTheme();
    });
    m_clock.start(60 * 1000);
}

bool ThemeManager::isDarkAt(int hour, int lightHour, int darkHour)
{
    // La plage claire peut passer minuit
    const bool light = lightHour <= darkHour
        ? hour >= lightHour && hour < darkHour
        : hour >= lightHour || hour < darkHour;
    return !light;
}

void ThemeManager::setLightHour(int hour)
{
    hour = qBound(0, hour, 23);
    if (m_lightHour == hour)
        return;
    m_lightHour = hour;
    writePreference(QStringLiteral("appearance/lightHour"), hour);
    emit autoHoursChanged();
    updateEffectiveTheme(m_mode == QStringLiteral("auto"));
}

void ThemeManager::setDarkHour(int hour)
{
    hour = qBound(0, hour, 23);
    if (m_darkHour == hour)
        return;
    m_darkHour = hour;
    writePreference(QStringLiteral("appearance/darkHour"), hour);
    emit autoHoursChanged();
    updateEffectiveTheme(m_mode == QStringLiteral("auto"));
}

QString ThemeManager::mode() const
{
    return m_mode;
}

bool ThemeManager::dark() const
{
    return m_dark;
}

QString ThemeManager::palette() const
{
    return m_palette;
}

void ThemeManager::setPalette(const QString &palette)
{
    const QString normalized = normalizePalette(palette);

    if (normalized.isEmpty() || m_palette == normalized)
        return;

    m_palette = normalized;

    saveSettings();

    emit paletteChanged();
}

QStringList ThemeManager::palettes() const
{
    // Ordre des pastilles d'accent de la maquette Nashi DE 1.1
    return {
        QStringLiteral("lilac"),
        QStringLiteral("mint"),
        QStringLiteral("rose"),
        QStringLiteral("sky"),
        QStringLiteral("sun"),
    };
}

// Nom de palette accepté, ou "" s'il est inconnu. Les anciens noms
// (avant Nashi DE 1.1) sont repris : "bubblegum" devient "rose".
QString ThemeManager::normalizePalette(const QString &palette)
{
    const QString normalized = palette.trimmed().toLower();

    if (normalized == QStringLiteral("bubblegum"))
        return QStringLiteral("rose");

    static const QStringList known = {
        QStringLiteral("lilac"),
        QStringLiteral("mint"),
        QStringLiteral("rose"),
        QStringLiteral("sky"),
        QStringLiteral("sun"),
    };

    return known.contains(normalized) ? normalized : QString();
}

QString ThemeManager::wallpaper() const
{
    return m_wallpaper;
}

void ThemeManager::setWallpaper(const QString &wallpaper)
{
    // Les sélecteurs de fichiers renvoient des URL file://
    QString value = wallpaper.trimmed();

    if (value.startsWith(QStringLiteral("file://")))
        value = QUrl(value).toLocalFile();
    value = knownWallpaper(value);

    if (m_wallpaper == value)
        return;

    m_wallpaper = value;
    saveSettings();
    emit wallpaperChanged();
}

bool ThemeManager::calmInterface() const
{
    return m_calmInterface;
}

void ThemeManager::setCalmInterface(bool calm)
{
    if (m_calmInterface == calm)
        return;

    m_calmInterface = calm;
    saveSettings();
    emit calmInterfaceChanged();
}

bool ThemeManager::reduceTransparency() const
{
    return m_reduceTransparency;
}

void ThemeManager::setReduceTransparency(bool reduce)
{
    if (m_reduceTransparency == reduce)
        return;

    m_reduceTransparency = reduce;
    saveSettings();
    emit reduceTransparencyChanged();
}

bool ThemeManager::reduceMotion() const
{
    return m_reduceMotion;
}

void ThemeManager::setReduceMotion(bool reduce)
{
    if (m_reduceMotion == reduce)
        return;

    m_reduceMotion = reduce;
    saveSettings();
    emit reduceMotionChanged();
}

void ThemeManager::setMode(const QString &mode)
{
    QString normalized =
        mode.trimmed().toLower();

    if (
        normalized != QStringLiteral("auto")
        && normalized != QStringLiteral("light")
        && normalized != QStringLiteral("dark")
    ) {
        return;
    }

    if (m_mode == normalized)
        return;

    m_mode = normalized;

    saveSettings();

    emit modeChanged();

    // Action explicite de l'utilisateur : seul cas où l'on touche
    // à la configuration KDE globale.
    updateEffectiveTheme(true);
}

void ThemeManager::setAutoMode()
{
    setMode(QStringLiteral("auto"));
}

void ThemeManager::setLightMode()
{
    setMode(QStringLiteral("light"));
}

void ThemeManager::setDarkMode()
{
    setMode(QStringLiteral("dark"));
}

void ThemeManager::cycleMode()
{
    if (m_mode == QStringLiteral("auto")) {
        setLightMode();
        return;
    }

    if (m_mode == QStringLiteral("light")) {
        setDarkMode();
        return;
    }

    setAutoMode();
}

void ThemeManager::watchSettings()
{
    m_settingsPath =
        QSettings(
            QStringLiteral("Nashi"),
            QStringLiteral("NashiDesktop")
        ).fileName();

    // QSettings écrit dans un fichier temporaire puis le renomme : le
    // fichier surveillé disparaît à chaque écriture. On surveille donc
    // aussi le dossier, et on remet le fichier sous surveillance.
    const QString dir = QFileInfo(m_settingsPath).absolutePath();
    QDir().mkpath(dir);
    m_watcher.addPath(dir);

    if (QFileInfo::exists(m_settingsPath))
        m_watcher.addPath(m_settingsPath);

    auto onChange = [this]()
    {
        if (QFileInfo::exists(m_settingsPath)
            && !m_watcher.files().contains(m_settingsPath)) {
            m_watcher.addPath(m_settingsPath);
        }

        reloadFromDisk();
    };

    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, onChange);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, onChange);
}

namespace {

const QStringList dockModes {
    QStringLiteral("always"), QStringLiteral("autohide"),
    QStringLiteral("dodge"), QStringLiteral("hidden")
};
const QStringList bottomStyles {
    QStringLiteral("bar"), QStringLiteral("dock")
};
// Le premier est le défaut
const QStringList airiPresences {
    QStringLiteral("discreet"), QStringLiteral("silent"), QStringLiteral("chatty")
};
const QStringList topStyles {
    QStringLiteral("vision"), QStringLiteral("classic")
};
const QStringList dockPositions {
    QStringLiteral("bottom"), QStringLiteral("left"), QStringLiteral("right")
};

// Valeur lue dans le fichier, ou la première (par défaut) si inconnue
QString knownValue(const QString &value, const QStringList &known)
{
    return known.contains(value) ? value : known.first();
}

} // namespace

void ThemeManager::setSpatial(bool enabled)
{
    if (m_spatial == enabled)
        return;

    m_spatial = enabled;
    writePreference(QStringLiteral("spatial/enabled"), enabled);
    emit spatialChanged();
}

bool ThemeManager::autoHideBars() const
{
    return m_autoHideBars;
}

void ThemeManager::setAutoHideBars(bool enabled)
{
    if (m_autoHideBars == enabled)
        return;

    m_autoHideBars = enabled;
    writePreference(QStringLiteral("desktop/autoHideBars"), enabled);
    emit autoHideBarsChanged();
}

bool ThemeManager::autoSpaces() const
{
    return m_autoSpaces;
}

void ThemeManager::setAutoSpaces(bool enabled)
{
    if (m_autoSpaces == enabled)
        return;

    m_autoSpaces = enabled;
    writePreference(QStringLiteral("desktop/autoSpaces"), enabled);
    emit autoSpacesChanged();
}

void ThemeManager::setSkyFollowsHour(bool follows)
{
    if (m_skyFollowsHour == follows)
        return;
    m_skyFollowsHour = follows;
    saveSettings();
    emit skyFollowsHourChanged();
}

bool ThemeManager::desktopClock() const
{
    return m_desktopClock;
}

void ThemeManager::setDesktopClock(bool visible)
{
    if (m_desktopClock == visible)
        return;

    m_desktopClock = visible;
    writePreference(QStringLiteral("desktop/clock"), visible);
    emit desktopClockChanged();
}

bool ThemeManager::airiAvatar() const
{
    return m_airiAvatar;
}

void ThemeManager::setAiriAvatar(bool visible)
{
    if (m_airiAvatar == visible)
        return;

    m_airiAvatar = visible;
    writePreference(QStringLiteral("airi/avatar"), visible);
    emit airiAvatarChanged();
}

bool ThemeManager::airiNotifications() const
{
    return m_airiNotifications;
}

void ThemeManager::setAiriNotifications(bool spoken)
{
    if (m_airiNotifications == spoken)
        return;

    m_airiNotifications = spoken;
    writePreference(QStringLiteral("airi/notifications"), spoken);
    emit airiNotificationsChanged();
}

bool ThemeManager::sessionSplash() const
{
    return m_sessionSplash;
}

void ThemeManager::setSessionSplash(bool shown)
{
    if (m_sessionSplash == shown)
        return;

    m_sessionSplash = shown;
    writePreference(QStringLiteral("session/splash"), shown);
    emit sessionSplashChanged();
}

QString ThemeManager::airiPresence() const
{
    return m_airiPresence;
}

void ThemeManager::setAiriPresence(const QString &presence)
{
    if (m_airiPresence == presence || !airiPresences.contains(presence))
        return;

    m_airiPresence = presence;
    writePreference(QStringLiteral("airi/presence"), presence);
    emit airiPresenceChanged();
}

QString ThemeManager::bottomStyle() const
{
    return m_bottomStyle;
}

void ThemeManager::setBottomStyle(const QString &value)
{
    if (m_bottomStyle == value || !bottomStyles.contains(value))
        return;

    m_bottomStyle = value;
    writePreference(QStringLiteral("desktop/bottom"), value);
    emit bottomStyleChanged();
}

QString ThemeManager::topStyle() const
{
    return m_topStyle;
}

void ThemeManager::setTopStyle(const QString &value)
{
    if (m_topStyle == value || !topStyles.contains(value))
        return;

    m_topStyle = value;
    writePreference(QStringLiteral("desktop/top"), value);
    emit topStyleChanged();
}

void ThemeManager::setAllScreens(bool all)
{
    if (m_allScreens == all)
        return;

    m_allScreens = all;
    writePreference(QStringLiteral("desktop/allScreens"), all);
    emit allScreensChanged();
}

int ThemeManager::dockSize() const
{
    return m_dockSize;
}

void ThemeManager::setDockSize(int size)
{
    size = qBound(36, size, 64);

    if (m_dockSize == size)
        return;

    m_dockSize = size;
    writePreference(QStringLiteral("desktop/dockSize"), size);
    emit dockSizeChanged();
}

bool ThemeManager::monitorTray() const
{
    return m_monitorTray;
}

void ThemeManager::setMonitorTray(bool show)
{
    if (m_monitorTray == show)
        return;

    m_monitorTray = show;
    writePreference(QStringLiteral("panel/monitorTray"), show);
    emit monitorTrayChanged();
}

QString ThemeManager::dockMode() const
{
    return m_dockMode;
}

void ThemeManager::setDockMode(const QString &value)
{
    if (m_dockMode == value || !dockModes.contains(value))
        return;

    m_dockMode = value;
    writePreference(QStringLiteral("dock/mode"), value);
    emit dockModeChanged();
}

QString ThemeManager::dockPosition() const
{
    return m_dockPosition;
}

void ThemeManager::setDockPosition(const QString &value)
{
    if (m_dockPosition == value || !dockPositions.contains(value))
        return;

    m_dockPosition = value;
    writePreference(QStringLiteral("dock/position"), value);
    emit dockPositionChanged();
}

bool ThemeManager::dockExtend() const
{
    return m_dockExtend;
}

void ThemeManager::setDockExtend(bool value)
{
    if (m_dockExtend == value)
        return;

    m_dockExtend = value;
    writePreference(QStringLiteral("dock/extend"), value);
    emit dockExtendChanged();
}

bool ThemeManager::dockShowRunning() const
{
    return m_dockShowRunning;
}

void ThemeManager::setDockShowRunning(bool value)
{
    if (m_dockShowRunning == value)
        return;

    m_dockShowRunning = value;
    writePreference(QStringLiteral("dock/showRunning"), value);
    emit dockShowRunningChanged();
}

bool ThemeManager::doNotDisturb() const
{
    return m_doNotDisturb;
}

void ThemeManager::setDoNotDisturb(bool enabled)
{
    if (m_doNotDisturb == enabled)
        return;

    m_doNotDisturb = enabled;
    writePreference(QStringLiteral("notifications/doNotDisturb"), enabled);
    emit doNotDisturbChanged();
}

bool ThemeManager::notificationBanners() const
{
    return m_notificationBanners;
}

void ThemeManager::setNotificationBanners(bool enabled)
{
    if (m_notificationBanners == enabled)
        return;

    m_notificationBanners = enabled;
    writePreference(QStringLiteral("notifications/banners"), enabled);
    emit notificationBannersChanged();
}

// Changement venu d'un autre processus Nashi : on suit, sans
// réappliquer le schéma KDE (celui qui a changé le thème l'a fait).
void ThemeManager::reloadFromDisk()
{
    const QString oldMode = m_mode;
    const int oldLightHour = m_lightHour;
    const int oldDarkHour = m_darkHour;
    const QString oldPalette = m_palette;
    const QString oldWallpaper = m_wallpaper;
    const bool oldCalm = m_calmInterface;
    const bool oldTransparency = m_reduceTransparency;
    const bool oldMotion = m_reduceMotion;
    const bool oldAutoHideBars = m_autoHideBars;
    const bool oldAutoSpaces = m_autoSpaces;
    const bool oldSkyFollowsHour = m_skyFollowsHour;
    const bool oldDesktopClock = m_desktopClock;
    const bool oldAiriAvatar = m_airiAvatar;
    const bool oldAiriNotifications = m_airiNotifications;
    const bool oldSessionSplash = m_sessionSplash;
    const QString oldAiriPresence = m_airiPresence;
    const bool oldSpatial = m_spatial;
    const QString oldBottomStyle = m_bottomStyle;
    const QString oldTopStyle = m_topStyle;
    const bool oldAllScreens = m_allScreens;
    const int oldDockSize = m_dockSize;
    const auto old_dockMode = m_dockMode;
    const auto old_dockPosition = m_dockPosition;
    const auto old_dockExtend = m_dockExtend;
    const auto old_dockShowRunning = m_dockShowRunning;
    const bool oldMonitorTray = m_monitorTray;
    const bool oldDoNotDisturb = m_doNotDisturb;
    const bool oldNotificationBanners = m_notificationBanners;

    loadSettings();

    if (m_palette != oldPalette)
        emit paletteChanged();

    if (m_wallpaper != oldWallpaper)
        emit wallpaperChanged();

    if (m_calmInterface != oldCalm)
        emit calmInterfaceChanged();

    if (m_reduceTransparency != oldTransparency)
        emit reduceTransparencyChanged();

    if (m_reduceMotion != oldMotion)
        emit reduceMotionChanged();

    if (m_spatial != oldSpatial)
        emit spatialChanged();

    if (m_autoHideBars != oldAutoHideBars)
        emit autoHideBarsChanged();
    if (m_autoSpaces != oldAutoSpaces)
        emit autoSpacesChanged();
    if (m_skyFollowsHour != oldSkyFollowsHour)
        emit skyFollowsHourChanged();
    if (m_desktopClock != oldDesktopClock)
        emit desktopClockChanged();
    if (m_airiAvatar != oldAiriAvatar)
        emit airiAvatarChanged();
    if (m_airiNotifications != oldAiriNotifications)
        emit airiNotificationsChanged();
    if (m_sessionSplash != oldSessionSplash)
        emit sessionSplashChanged();
    if (m_airiPresence != oldAiriPresence)
        emit airiPresenceChanged();

    if (m_bottomStyle != oldBottomStyle)
        emit bottomStyleChanged();

    if (m_topStyle != oldTopStyle)
        emit topStyleChanged();

    if (m_allScreens != oldAllScreens)
        emit allScreensChanged();

    if (m_dockSize != oldDockSize)
        emit dockSizeChanged();

    if (m_dockMode != old_dockMode)
        emit dockModeChanged();

    if (m_dockPosition != old_dockPosition)
        emit dockPositionChanged();

    if (m_dockExtend != old_dockExtend)
        emit dockExtendChanged();

    if (m_dockShowRunning != old_dockShowRunning)
        emit dockShowRunningChanged();

    if (m_monitorTray != oldMonitorTray)
        emit monitorTrayChanged();

    if (m_doNotDisturb != oldDoNotDisturb)
        emit doNotDisturbChanged();

    if (m_notificationBanners != oldNotificationBanners)
        emit notificationBannersChanged();

    const bool hoursChanged = m_lightHour != oldLightHour || m_darkHour != oldDarkHour;
    if (hoursChanged)
        emit autoHoursChanged();

    if (m_mode != oldMode)
        emit modeChanged();

    if (m_mode != oldMode || hoursChanged)
        updateEffectiveTheme();
}

void ThemeManager::loadSettings()
{
    QSettings settings(
        QStringLiteral("Nashi"),
        QStringLiteral("NashiDesktop")
    );

    // Relit le disque : un autre processus a pu écrire depuis
    settings.sync();

    const QString savedMode =
        settings.value(
            QStringLiteral("appearance/mode"),
            QStringLiteral("dark")
        ).toString().toLower();

    if (
        savedMode == QStringLiteral("auto")
        || savedMode == QStringLiteral("light")
        || savedMode == QStringLiteral("dark")
    ) {
        m_mode = savedMode;
    } else {
        m_mode = QStringLiteral("dark");
    }

    m_lightHour = qBound(0, settings.value(QStringLiteral("appearance/lightHour"), 7).toInt(), 23);
    m_darkHour = qBound(0, settings.value(QStringLiteral("appearance/darkHour"), 19).toInt(), 23);

    const QString savedPalette = normalizePalette(
        settings.value(
            QStringLiteral("appearance/palette"),
            QStringLiteral("lilac")
        ).toString()
    );

    m_palette = savedPalette.isEmpty()
        ? QStringLiteral("lilac")
        : savedPalette;

    m_wallpaper = knownWallpaper(settings.value(QStringLiteral("appearance/wallpaper")).toString());
    m_skyFollowsHour = settings.value(QStringLiteral("appearance/skyFollowsHour"), false).toBool();

    m_calmInterface =
        settings.value(QStringLiteral("accessibility/calmInterface"), false).toBool();
    m_reduceTransparency =
        settings.value(QStringLiteral("accessibility/reduceTransparency"), false).toBool();
    m_reduceMotion =
        settings.value(QStringLiteral("accessibility/reduceMotion"), false).toBool();

    m_spatial = settings.value(QStringLiteral("spatial/enabled"), true).toBool();
    m_autoHideBars = settings.value(QStringLiteral("desktop/autoHideBars"), true).toBool();
    m_autoSpaces = settings.value(QStringLiteral("desktop/autoSpaces"), true).toBool();
    m_desktopClock = settings.value(QStringLiteral("desktop/clock"), true).toBool();
    m_airiAvatar = settings.value(QStringLiteral("airi/avatar"), true).toBool();
    m_airiNotifications = settings.value(QStringLiteral("airi/notifications"), true).toBool();
    m_sessionSplash = settings.value(QStringLiteral("session/splash"), true).toBool();
    m_airiPresence = knownValue(settings.value(QStringLiteral("airi/presence")).toString(), airiPresences);
    m_bottomStyle = knownValue(settings.value(QStringLiteral("desktop/bottom")).toString(), bottomStyles);
    m_topStyle = knownValue(settings.value(QStringLiteral("desktop/top")).toString(), topStyles);
    m_allScreens = settings.value(QStringLiteral("desktop/allScreens"), true).toBool();
    m_dockSize = qBound(36, settings.value(QStringLiteral("desktop/dockSize"), 48).toInt(), 64);
    m_dockMode = knownValue(settings.value(QStringLiteral("dock/mode")).toString(), dockModes);
    m_dockPosition = knownValue(settings.value(QStringLiteral("dock/position")).toString(), dockPositions);
    m_dockExtend = settings.value(QStringLiteral("dock/extend"), false).toBool();
    m_dockShowRunning = settings.value(QStringLiteral("dock/showRunning"), true).toBool();
    m_monitorTray = settings.value(QStringLiteral("panel/monitorTray"), false).toBool();
    m_doNotDisturb = settings.value(QStringLiteral("notifications/doNotDisturb"), false).toBool();
    m_notificationBanners = settings.value(QStringLiteral("notifications/banners"), true).toBool();
}

void ThemeManager::saveSettings()
{
    QSettings settings(
        QStringLiteral("Nashi"),
        QStringLiteral("NashiDesktop")
    );

    settings.setValue(
        QStringLiteral("appearance/mode"),
        m_mode
    );

    settings.setValue(
        QStringLiteral("appearance/palette"),
        m_palette
    );

    settings.setValue(QStringLiteral("appearance/wallpaper"), m_wallpaper);
    settings.setValue(QStringLiteral("appearance/skyFollowsHour"), m_skyFollowsHour);

    settings.setValue(QStringLiteral("accessibility/calmInterface"), m_calmInterface);
    settings.setValue(QStringLiteral("accessibility/reduceTransparency"), m_reduceTransparency);
    settings.setValue(QStringLiteral("accessibility/reduceMotion"), m_reduceMotion);

    settings.sync();
}

void ThemeManager::updateEffectiveTheme(bool applyToSystem)
{
    bool shouldBeDark = false;

    if (m_mode == QStringLiteral("dark")) {
        shouldBeDark = true;
    }
    else if (m_mode == QStringLiteral("light")) {
        shouldBeDark = false;
    }
    else {
        shouldBeDark = isDarkAt(QTime::currentTime().hour(), m_lightHour, m_darkHour);
    }

    const bool changed =
        m_dark != shouldBeDark;

    m_dark = shouldBeDark;

    if (applyToSystem)
        applyNashiThemeToApps();

    if (changed)
        emit darkChanged();
}

void ThemeManager::themeAppsOnFirstStart()
{
    const KConfig globals(QStringLiteral("kdeglobals"), KConfig::SimpleConfig);
    const bool schemed = !globals.group(QStringLiteral("General")).readEntry("ColorScheme", QString()).isEmpty();
    const QString gtkConfig = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    if (!schemed)
        applyNashiThemeToApps();
    else if (NashiGtkTheme::current(gtkConfig) != NashiGtkTheme::themeName(m_dark))
        applyGtkTheme();
    applyFirefoxTheme();
}

// Firefox en Calme : ses profils, à l'ancien ou au nouvel emplacement
void ThemeManager::applyFirefoxTheme()
{
    const QString source = QStandardPaths::locate(QStandardPaths::GenericDataLocation,
        QStringLiteral("nashi/firefox"), QStandardPaths::LocateDirectory);
    const QString config = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    NashiFirefoxTheme::apply(config + QStringLiteral("/mozilla/firefox"), source);
    NashiFirefoxTheme::apply(QDir::homePath() + QStringLiteral("/.mozilla/firefox"), source);
}

// Les applications GTK et Firefox : le thème GTK de Nashi, clair ou sombre
void ThemeManager::applyGtkTheme()
{
    const QString config = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    NashiGtkTheme::apply(config, m_dark);
    NashiGtkTheme::applyDesktopSettings(m_dark);
}

void ThemeManager::applyNashiThemeToApps()
{
    applyGtkTheme();

    const QString colorScheme =
        m_dark
            ? QStringLiteral("NashiDark")
            : QStringLiteral("NashiLight");

    // Seul le schéma de couleurs des applications KDE est modifié.
    // Nashi ne touche plus à kwinrc : écrire blurEnabled puis forcer
    // un « reconfigure » de KWin à chaque changement de thème changeait
    // aussi la session Plasma de l'utilisateur et rechargeait tous les
    // effets, sans rien apporter (le shell ne demande pas de flou).
    const QString schemeFile =
        QStandardPaths::locate(
            QStandardPaths::GenericDataLocation,
            QStringLiteral("color-schemes/%1.colors").arg(colorScheme)
        );

    if (schemeFile.isEmpty()) {
        qWarning()
            << "Nashi ThemeManager: schéma" << colorScheme
            << "non installé, applications KDE inchangées"
            << "(voir session/README.md)";
        return;
    }

    // Écrit directement dans kdeglobals, comme plasma-apply-colorscheme
    // (qui vient de plasma-workspace), puis prévient les applications
    KConfig globals(QStringLiteral("kdeglobals"), KConfig::SimpleConfig);
    bool changed = false;
    if (!NashiColorScheme::apply(schemeFile, colorScheme, globals, &changed)) {
        qWarning() << "Nashi ThemeManager: impossible d'appliquer le schéma" << colorScheme;
        return;
    }
    if (changed)
        NashiColorScheme::notifyApplications();
}