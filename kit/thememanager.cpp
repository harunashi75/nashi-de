#include "thememanager.h"

#include "colorscheme.h"
#include "firefoxtheme.h"
#include "accents.h"
#include "gtktheme.h"

#include <KConfig>
#include <KConfigGroup>

#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QLocale>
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

// Le premier est le défaut
const QStringList airiPresences {
    QStringLiteral("discreet"), QStringLiteral("silent"), QStringLiteral("chatty")
};
const QStringList backgrounds {
    QStringLiteral("sky"), QStringLiteral("aura"), QStringLiteral("image")
};
const QStringList skyEffectLevels {
    QStringLiteral("discreet"), QStringLiteral("faint"), QStringLiteral("none")
};

// Le choix, ou l'unité du pays de la langue
QString knownTemperatureUnit(const QString &value)
{
    const QString fahrenheit = QStringLiteral("fahrenheit"), celsius = QStringLiteral("celsius");
    if (value == fahrenheit || value == celsius)
        return value;
    return QLocale().measurementSystem() == QLocale::ImperialUSSystem ? fahrenheit : celsius;
}

// Valeur lue dans le fichier, ou la première (par défaut) si inconnue
QString knownValue(const QString &value, const QStringList &known)
{
    return known.contains(value) ? value : known.first();
}

}

static int knownTextSize(int percent)
{
    return percent >= 130 ? 130 : percent >= 115 ? 115 : 100;
}

// Trois durées seulement : la valeur la plus proche par défaut
static int knownDisplayTime(int factor)
{
    return factor >= 4 ? 4 : factor >= 2 ? 2 : 1;
}

ThemeManager::ThemeManager(QObject *parent)
    : QObject(parent)
{
    loadSettings();
    updateSun();
    updateEffectiveTheme();
    watchSettings();

    // Vérifié chaque minute : suit aussi un réveil après une veille ou un
    // changement d'heure du système
    connect(&m_clock, &QTimer::timeout, this, [this] {
        updateSun();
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
    updateSun();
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
    updateSun();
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
    QStringList ids;
    for (const NashiAccents::Accent &accent : NashiAccents::All)
        ids.append(accent.id);
    return ids;
}

QVariantMap ThemeManager::accentColors(bool dark) const
{
    QVariantMap colors;
    for (const NashiAccents::Accent &accent : NashiAccents::All)
        colors.insert(accent.id, QColor(dark ? accent.dark : accent.light));
    return colors;
}

// Nom de palette accepté, ou "" s'il est inconnu. Les noms d'avant 0.4.0
// deviennent l'accent le plus proche ; le lilas, l'ancien accent de départ,
// devient la poire, le nouveau.
QString ThemeManager::normalizePalette(const QString &palette)
{
    const QString normalized = palette.trimmed().toLower();

    static const QHash<QString, QString> renamed {
        { QStringLiteral("lilac"), QStringLiteral("pear") },
        { QStringLiteral("mint"), QStringLiteral("azure") },
        { QStringLiteral("rose"), QStringLiteral("sakura") },
        { QStringLiteral("bubblegum"), QStringLiteral("sakura") },
        { QStringLiteral("sky"), QStringLiteral("azure") },
        { QStringLiteral("sun"), QStringLiteral("yuzu") },
    };
    const QString name = renamed.value(normalized, normalized);

    for (const NashiAccents::Accent &accent : NashiAccents::All) {
        if (accent.id == name)
            return name;
    }
    return {};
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

QUrl ThemeManager::wallpaperUrl() const
{
    return m_wallpaper.startsWith(u'/') ? QUrl::fromLocalFile(m_wallpaper) : QUrl();
}

void ThemeManager::setBackground(const QString &background)
{
    if (m_background == background || !backgrounds.contains(background))
        return;
    m_background = background;
    writePreference(QStringLiteral("appearance/background"), background);
    emit backgroundChanged();
}

void ThemeManager::setSkyEffects(const QString &effects)
{
    if (m_skyEffects == effects || !skyEffectLevels.contains(effects))
        return;
    m_skyEffects = effects;
    writePreference(QStringLiteral("appearance/skyEffects"), effects);
    emit skyEffectsChanged();
}

void ThemeManager::setTemperatureUnit(const QString &unit)
{
    if (m_temperatureUnit == unit || knownTemperatureUnit(unit) != unit)
        return;
    m_temperatureUnit = unit;
    writePreference(QStringLiteral("appearance/temperatureUnit"), unit);
    emit temperatureUnitChanged();
}

void ThemeManager::setPlace(const QString &city, double latitude, double longitude)
{
    if (city.isEmpty() && m_city.isEmpty())
        return;
    if (city == m_city && latitude == m_latitude && longitude == m_longitude)
        return;
    m_city = city;
    m_latitude = latitude;
    m_longitude = longitude;
    QSettings settings(QStringLiteral("Nashi"), QStringLiteral("NashiDesktop"));
    if (city.isEmpty()) {
        settings.remove(QStringLiteral("place"));
    } else {
        settings.setValue(QStringLiteral("place/city"), city);
        settings.setValue(QStringLiteral("place/latitude"), latitude);
        settings.setValue(QStringLiteral("place/longitude"), longitude);
    }
    settings.sync();
    emit placeChanged();
    updateSun();
    updateEffectiveTheme(m_mode == QStringLiteral("auto"));
}

void ThemeManager::clearPlace()
{
    setPlace({}, 0, 0);
}

void ThemeManager::updateSun()
{
    const QDateTime now = QDateTime::currentDateTime();
    m_sun = m_city.isEmpty() ? NashiSun::byHours(now.time(), m_lightHour, m_darkHour)
                             : NashiSun::at(now, m_latitude, m_longitude);
    emit sunChanged();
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

void ThemeManager::setHighContrast(bool contrast)
{
    if (m_highContrast == contrast)
        return;

    m_highContrast = contrast;
    saveSettings();
    emit highContrastChanged();
}

void ThemeManager::setTextSize(int percent)
{
    percent = knownTextSize(percent);
    if (m_textSize == percent)
        return;

    m_textSize = percent;
    saveSettings();
    emit textSizeChanged();
}

void ThemeManager::setDisplayTime(int factor)
{
    factor = knownDisplayTime(factor);
    if (m_displayTime == factor)
        return;

    m_displayTime = factor;
    saveSettings();
    emit displayTimeChanged();
}

void ThemeManager::setMode(const QString &mode)
{
    QString normalized = mode.trimmed().toLower();

    if (normalized != QStringLiteral("auto") && normalized != QStringLiteral("light")
            && normalized != QStringLiteral("dark")) {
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
    m_settingsPath = QSettings(QStringLiteral("Nashi"), QStringLiteral("NashiDesktop")).fileName();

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

void ThemeManager::setSkyFollowsHour(bool follows)
{
    if (m_skyFollowsHour == follows)
        return;
    m_skyFollowsHour = follows;
    saveSettings();
    emit skyFollowsHourChanged();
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

// Changement venu d'un autre processus Nashi : on suit, sans
// réappliquer le schéma KDE (celui qui a changé le thème l'a fait).
void ThemeManager::reloadFromDisk()
{
    const QString oldMode = m_mode;
    const int oldLightHour = m_lightHour;
    const int oldDarkHour = m_darkHour;
    const QString oldPalette = m_palette;
    const QString oldWallpaper = m_wallpaper;
    const QString oldBackground = m_background;
    const QString oldSkyEffects = m_skyEffects;
    const QString oldTemperatureUnit = m_temperatureUnit;
    const QString oldCity = m_city;
    const double oldLatitude = m_latitude;
    const double oldLongitude = m_longitude;
    const bool oldCalm = m_calmInterface;
    const bool oldTransparency = m_reduceTransparency;
    const bool oldMotion = m_reduceMotion;
    const bool oldContrast = m_highContrast;
    const int oldTextSize = m_textSize;
    const int oldDisplayTime = m_displayTime;
    const bool oldAutoHideBars = m_autoHideBars;
    const bool oldSkyFollowsHour = m_skyFollowsHour;
    const bool oldSessionSplash = m_sessionSplash;
    const QString oldAiriPresence = m_airiPresence;
    const bool oldSpatial = m_spatial;
    const bool oldDoNotDisturb = m_doNotDisturb;

    loadSettings();

    if (m_palette != oldPalette)
        emit paletteChanged();

    if (m_wallpaper != oldWallpaper)
        emit wallpaperChanged();
    if (m_background != oldBackground)
        emit backgroundChanged();
    if (m_skyEffects != oldSkyEffects)
        emit skyEffectsChanged();
    if (m_temperatureUnit != oldTemperatureUnit)
        emit temperatureUnitChanged();
    const bool moved = m_city != oldCity || m_latitude != oldLatitude || m_longitude != oldLongitude;
    if (moved)
        emit placeChanged();

    if (m_calmInterface != oldCalm)
        emit calmInterfaceChanged();

    if (m_reduceTransparency != oldTransparency)
        emit reduceTransparencyChanged();

    if (m_reduceMotion != oldMotion)
        emit reduceMotionChanged();

    if (m_highContrast != oldContrast)
        emit highContrastChanged();

    if (m_textSize != oldTextSize)
        emit textSizeChanged();

    if (m_displayTime != oldDisplayTime)
        emit displayTimeChanged();

    if (m_spatial != oldSpatial)
        emit spatialChanged();

    if (m_autoHideBars != oldAutoHideBars)
        emit autoHideBarsChanged();
    if (m_skyFollowsHour != oldSkyFollowsHour)
        emit skyFollowsHourChanged();
    if (m_sessionSplash != oldSessionSplash)
        emit sessionSplashChanged();
    if (m_airiPresence != oldAiriPresence)
        emit airiPresenceChanged();

    if (m_doNotDisturb != oldDoNotDisturb)
        emit doNotDisturbChanged();


    const bool hoursChanged = m_lightHour != oldLightHour || m_darkHour != oldDarkHour;
    if (hoursChanged)
        emit autoHoursChanged();
    if (hoursChanged || moved)
        updateSun();

    if (m_mode != oldMode)
        emit modeChanged();

    if (m_mode != oldMode || hoursChanged || moved)
        updateEffectiveTheme();
}

void ThemeManager::loadSettings()
{
    QSettings settings(QStringLiteral("Nashi"), QStringLiteral("NashiDesktop"));

    // Relit le disque : un autre processus a pu écrire depuis
    settings.sync();

    const QString savedMode =
        settings.value(QStringLiteral("appearance/mode"), QStringLiteral("dark")).toString().toLower();

    if (savedMode == QStringLiteral("auto") || savedMode == QStringLiteral("light")
            || savedMode == QStringLiteral("dark")) {
        m_mode = savedMode;
    } else {
        m_mode = QStringLiteral("dark");
    }

    m_lightHour = qBound(0, settings.value(QStringLiteral("appearance/lightHour"), 7).toInt(), 23);
    m_darkHour = qBound(0, settings.value(QStringLiteral("appearance/darkHour"), 19).toInt(), 23);

    const QString savedPalette =
        normalizePalette(settings.value(QStringLiteral("appearance/palette"),
        QString(NashiAccents::Default)).toString());

    m_palette = savedPalette.isEmpty()
        ? QString(NashiAccents::Default)
        : savedPalette;

    m_wallpaper = knownWallpaper(settings.value(QStringLiteral("appearance/wallpaper")).toString());
    m_background = knownValue(settings.value(QStringLiteral("appearance/background")).toString(), backgrounds);
    m_skyEffects = knownValue(settings.value(QStringLiteral("appearance/skyEffects")).toString(), skyEffectLevels);
    m_temperatureUnit = knownTemperatureUnit(settings.value(QStringLiteral("appearance/temperatureUnit")).toString());
    m_city = settings.value(QStringLiteral("place/city")).toString();
    m_latitude = settings.value(QStringLiteral("place/latitude")).toDouble();
    m_longitude = settings.value(QStringLiteral("place/longitude")).toDouble();
    m_skyFollowsHour = settings.value(QStringLiteral("appearance/skyFollowsHour"), false).toBool();

    m_calmInterface = settings.value(QStringLiteral("accessibility/calmInterface"), false).toBool();
    m_reduceTransparency = settings.value(QStringLiteral("accessibility/reduceTransparency"), false).toBool();
    m_reduceMotion = settings.value(QStringLiteral("accessibility/reduceMotion"), false).toBool();
    m_highContrast = settings.value(QStringLiteral("accessibility/highContrast"), false).toBool();
    m_textSize = knownTextSize(settings.value(QStringLiteral("accessibility/textSize"), 100).toInt());
    m_displayTime = knownDisplayTime(settings.value(QStringLiteral("accessibility/displayTime"), 1).toInt());

    m_spatial = settings.value(QStringLiteral("spatial/enabled"), true).toBool();
    m_autoHideBars = settings.value(QStringLiteral("desktop/autoHideBars"), true).toBool();
    m_sessionSplash = settings.value(QStringLiteral("session/splash"), true).toBool();
    m_airiPresence = knownValue(settings.value(QStringLiteral("airi/presence")).toString(), airiPresences);
    m_doNotDisturb = settings.value(QStringLiteral("notifications/doNotDisturb"), false).toBool();
}

void ThemeManager::saveSettings()
{
    QSettings settings(QStringLiteral("Nashi"), QStringLiteral("NashiDesktop"));

    settings.setValue(QStringLiteral("appearance/mode"), m_mode);

    settings.setValue(QStringLiteral("appearance/palette"), m_palette);

    settings.setValue(QStringLiteral("appearance/wallpaper"), m_wallpaper);
    settings.setValue(QStringLiteral("appearance/skyFollowsHour"), m_skyFollowsHour);

    settings.setValue(QStringLiteral("accessibility/calmInterface"), m_calmInterface);
    settings.setValue(QStringLiteral("accessibility/reduceTransparency"), m_reduceTransparency);
    settings.setValue(QStringLiteral("accessibility/reduceMotion"), m_reduceMotion);
    settings.setValue(QStringLiteral("accessibility/highContrast"), m_highContrast);
    settings.setValue(QStringLiteral("accessibility/textSize"), m_textSize);
    settings.setValue(QStringLiteral("accessibility/displayTime"), m_displayTime);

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
    else if (!m_city.isEmpty()) {
        shouldBeDark = !m_sun.up;
    }
    else {
        shouldBeDark = isDarkAt(QTime::currentTime().hour(), m_lightHour, m_darkHour);
    }

    const bool changed = m_dark != shouldBeDark;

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

    const QString colorScheme = m_dark ? QStringLiteral("NashiDark")
            : QStringLiteral("NashiLight");

    // Seul le schéma de couleurs des applications KDE est modifié.
    // Nashi ne touche plus à kwinrc : écrire blurEnabled puis forcer
    // un « reconfigure » de KWin à chaque changement de thème changeait
    // aussi la session Plasma de l'utilisateur et rechargeait tous les
    // effets, sans rien apporter (le shell ne demande pas de flou).
    const QString schemeFile =
        QStandardPaths::locate(QStandardPaths::GenericDataLocation,
        QStringLiteral("color-schemes/%1.colors").arg(colorScheme));

    if (schemeFile.isEmpty()) {
        qWarning() << "Nashi ThemeManager: schéma" << colorScheme
            << "non installé, applications KDE inchangées" << "(voir session/README.md)";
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