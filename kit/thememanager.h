#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include "sun.h"

#include <QFileSystemWatcher>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// Mode (auto / clair / sombre) et palette de Nashi, partagés par le
// shell et toutes les apps Nashi.
//
// L'état vit dans ~/.config/Nashi/NashiDesktop.conf. Chaque processus
// a sa propre instance (singleton QML créé par le moteur) et surveille
// ce fichier : un changement fait dans Réglages se voit aussitôt dans
// le shell, et inversement.
class ThemeManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY modeChanged)

    // Mode auto : clair du lever au coucher du soleil si une ville est choisie,
    // sinon clair à partir de lightHour et sombre à partir de darkHour
    Q_PROPERTY(int lightHour READ lightHour WRITE setLightHour NOTIFY autoHoursChanged)
    Q_PROPERTY(int darkHour READ darkHour WRITE setDarkHour NOTIFY autoHoursChanged)

    Q_PROPERTY(bool dark READ dark NOTIFY darkChanged)

    Q_PROPERTY(QString palette READ palette WRITE setPalette NOTIFY paletteChanged)

    // Fond du bureau : « sky » (le ciel, suit l'heure et la météo), « aura »
    // ou « image » (celle de wallpaper)
    Q_PROPERTY(QString background READ background WRITE setBackground NOTIFY backgroundChanged)
    // Chemin de l'image choisie, gardé même quand un autre fond est montré
    Q_PROPERTY(QString wallpaper READ wallpaper WRITE setWallpaper NOTIFY wallpaperChanged)
    Q_PROPERTY(QUrl wallpaperUrl READ wallpaperUrl NOTIFY wallpaperChanged)
    // Pluie, neige, nuages : « discreet », « faint » ou « none » (couleurs seules)
    // « celsius » ou « fahrenheit » ; sans choix, celle du pays de la langue
    Q_PROPERTY(QString temperatureUnit READ temperatureUnit WRITE setTemperatureUnit NOTIFY temperatureUnitChanged)
    Q_PROPERTY(QString skyEffects READ skyEffects WRITE setSkyEffects NOTIFY skyEffectsChanged)

    // La ville choisie : le soleil du mode auto et du ciel, et la météo.
    // Vide : rien n'est demandé sur Internet
    Q_PROPERTY(QString city READ city NOTIFY placeChanged)
    // Où est le soleil (sun.h), revu chaque minute
    Q_PROPERTY(double sunHeight READ sunHeight NOTIFY sunChanged)
    Q_PROPERTY(double sunProgress READ sunProgress NOTIFY sunChanged)
    Q_PROPERTY(bool sunUp READ sunUp NOTIFY sunChanged)

    // Confort & accessibilité (maquette : .access-card)
    Q_PROPERTY(bool calmInterface READ calmInterface WRITE setCalmInterface NOTIFY calmInterfaceChanged)

    Q_PROPERTY(bool reduceTransparency READ reduceTransparency WRITE setReduceTransparency NOTIFY reduceTransparencyChanged)

    Q_PROPERTY(bool reduceMotion READ reduceMotion WRITE setReduceMotion NOTIFY reduceMotionChanged)

    Q_PROPERTY(bool highContrast READ highContrast WRITE setHighContrast NOTIFY highContrastChanged)

    // Taille du texte, en pour cent : 100, 115 ou 130
    Q_PROPERTY(int textSize READ textSize WRITE setTextSize NOTIFY textSizeChanged)

    // Combien de fois plus longtemps restent les contrôles éphémères : 1, 2 ou 4
    Q_PROPERTY(int displayTime READ displayTime WRITE setDisplayTime NOTIFY displayTimeChanged)

    // Nashi Spatial : les fenêtres sont disposées par le bureau
    Q_PROPERTY(bool spatial READ spatial WRITE setSpatial NOTIFY spatialChanged)
    // Les fenêtres Nashi cachent leurs boutons : Spatial les dispose
    Q_PROPERTY(bool managedWindows READ managedWindows NOTIFY spatialChanged)
    Q_PROPERTY(bool autoHideBars READ autoHideBars WRITE setAutoHideBars NOTIFY autoHideBarsChanged)
    // Nashi Flow prend les couleurs de l'aube, du jour et du soir
    Q_PROPERTY(bool skyFollowsHour READ skyFollowsHour WRITE setSkyFollowsHour NOTIFY skyFollowsHourChanged)
    // L'écran de chargement de la session (nashi-splash)
    Q_PROPERTY(bool sessionSplash READ sessionSplash WRITE setSessionSplash NOTIFY sessionSplashChanged)
    // Ce qu'Airi dit d'elle-même : « silent », « discreet » ou « chatty »
    Q_PROPERTY(QString airiPresence READ airiPresence WRITE setAiriPresence NOTIFY airiPresenceChanged)
    Q_PROPERTY(bool doNotDisturb READ doNotDisturb WRITE setDoNotDisturb NOTIFY doNotDisturbChanged)

public:
    explicit ThemeManager(QObject *parent = nullptr);

    QString mode() const;
    void setMode(const QString &mode);

    bool dark() const;

    int lightHour() const { return m_lightHour; }
    void setLightHour(int hour);
    int darkHour() const { return m_darkHour; }
    void setDarkHour(int hour);
    static bool isDarkAt(int hour, int lightHour, int darkHour);

    QString palette() const;
    void setPalette(const QString &palette);

    QString wallpaper() const;
    void setWallpaper(const QString &wallpaper);
    QUrl wallpaperUrl() const;

    QString background() const { return m_background; }
    void setBackground(const QString &background);
    QString skyEffects() const { return m_skyEffects; }
    void setSkyEffects(const QString &effects);
    QString temperatureUnit() const { return m_temperatureUnit; }
    void setTemperatureUnit(const QString &unit);

    QString city() const { return m_city; }
    double latitude() const { return m_latitude; }
    double longitude() const { return m_longitude; }
    Q_INVOKABLE void setPlace(const QString &city, double latitude, double longitude);
    Q_INVOKABLE void clearPlace();

    double sunHeight() const { return m_sun.height; }
    double sunProgress() const { return m_sun.progress; }
    bool sunUp() const { return m_sun.up; }

    bool calmInterface() const;
    void setCalmInterface(bool calm);

    bool reduceTransparency() const;
    void setReduceTransparency(bool reduce);

    bool reduceMotion() const;
    void setReduceMotion(bool reduce);

    bool highContrast() const { return m_highContrast; }
    void setHighContrast(bool contrast);

    int textSize() const { return m_textSize; }
    void setTextSize(int percent);

    int displayTime() const { return m_displayTime; }
    void setDisplayTime(int factor);

    bool spatial() const { return m_spatial; }
    // Dans la session Nashi seulement : ailleurs personne ne les disposerait
    bool managedWindows() const
    {
        return m_spatial && qEnvironmentVariable("XDG_CURRENT_DESKTOP").contains(QLatin1String("Nashi"));
    }
    void setSpatial(bool enabled);
    // Barre « Demande » et panneau Vision cachés devant les fenêtres : elles
    // ont tout l’écran
    bool autoHideBars() const;
    void setAutoHideBars(bool enabled);
    bool skyFollowsHour() const { return m_skyFollowsHour; }
    void setSkyFollowsHour(bool follows);
    bool sessionSplash() const;
    void setSessionSplash(bool shown);
    QString airiPresence() const;
    void setAiriPresence(const QString &presence);
    bool doNotDisturb() const;
    void setDoNotDisturb(bool enabled);

    Q_INVOKABLE void setAutoMode();
    Q_INVOKABLE void setLightMode();
    Q_INVOKABLE void setDarkMode();
    Q_INVOKABLE void cycleMode();

    // Accents proposés (accents.h) : pear, sakura, yuzu, azure, plum
    Q_INVOKABLE QStringList palettes() const;
    // Nom → couleur, vive ou assombrie pour le texte sur fond clair
    Q_INVOKABLE QVariantMap accentColors(bool dark) const;

    Q_INVOKABLE void applyNashiThemeToApps();
    // Un compte qui n'a encore aucune couleur KDE reçoit celles de Nashi
    void themeAppsOnFirstStart();

signals:
    void modeChanged();
    void darkChanged();
    void autoHoursChanged();
    void paletteChanged();
    void wallpaperChanged();
    void backgroundChanged();
    void skyEffectsChanged();
    void temperatureUnitChanged();
    void placeChanged();
    void sunChanged();
    void calmInterfaceChanged();
    void reduceTransparencyChanged();
    void reduceMotionChanged();
    void highContrastChanged();
    void textSizeChanged();
    void displayTimeChanged();
    void autoHideBarsChanged();
    void skyFollowsHourChanged();
    void airiPresenceChanged();
    void sessionSplashChanged();
    void spatialChanged();
    void doNotDisturbChanged();

private:
    QString m_mode = QStringLiteral("dark");
    QString m_palette = QStringLiteral("pear");

    bool m_dark = false;
    int m_lightHour = 7;
    int m_darkHour = 19;
    QTimer m_clock;

    QString m_wallpaper;
    QString m_background = QStringLiteral("sky");
    QString m_skyEffects = QStringLiteral("discreet");
    QString m_temperatureUnit = QStringLiteral("celsius");
    QString m_city;
    double m_latitude = 0;
    double m_longitude = 0;
    NashiSun::Position m_sun;
    bool m_calmInterface = false;
    bool m_reduceTransparency = false;
    bool m_reduceMotion = false;
    bool m_highContrast = false;
    int m_textSize = 100;
    int m_displayTime = 1;
    bool m_autoHideBars = true;
    bool m_skyFollowsHour = false;
    bool m_sessionSplash = true;
    QString m_airiPresence = QStringLiteral("discreet");
    bool m_spatial = true;
    bool m_doNotDisturb = false;

    QFileSystemWatcher m_watcher;
    QString m_settingsPath;

    static QString normalizePalette(const QString &palette);

    void loadSettings();
    void watchSettings();
    void reloadFromDisk();
    void saveSettings();
    void updateSun();
    void updateEffectiveTheme(bool applyToSystem = false);
    void applyGtkTheme();
    void applyFirefoxTheme();
};

#endif // THEMEMANAGER_H