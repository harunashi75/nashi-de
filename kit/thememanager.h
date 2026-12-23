#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include <QFileSystemWatcher>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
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

    Q_PROPERTY(
        QString mode
        READ mode
        WRITE setMode
        NOTIFY modeChanged
    )

    // Mode auto : clair à partir de lightHour, sombre à partir de darkHour
    Q_PROPERTY(int lightHour READ lightHour WRITE setLightHour NOTIFY autoHoursChanged)
    Q_PROPERTY(int darkHour READ darkHour WRITE setDarkHour NOTIFY autoHoursChanged)

    Q_PROPERTY(
        bool dark
        READ dark
        NOTIFY darkChanged
    )

    Q_PROPERTY(
        QString palette
        READ palette
        WRITE setPalette
        NOTIFY paletteChanged
    )

    // Fond d'écran : "" = Nashi Flow selon le thème, "flow:dark",
    // "flow:light", sinon chemin d'une image
    Q_PROPERTY(
        QString wallpaper
        READ wallpaper
        WRITE setWallpaper
        NOTIFY wallpaperChanged
    )

    // Confort & accessibilité (maquette : .access-card)
    Q_PROPERTY(
        bool calmInterface
        READ calmInterface
        WRITE setCalmInterface
        NOTIFY calmInterfaceChanged
    )

    Q_PROPERTY(
        bool reduceTransparency
        READ reduceTransparency
        WRITE setReduceTransparency
        NOTIFY reduceTransparencyChanged
    )

    Q_PROPERTY(
        bool reduceMotion
        READ reduceMotion
        WRITE setReduceMotion
        NOTIFY reduceMotionChanged
    )

    // Nashi Spatial : les fenêtres sont disposées par le bureau
    Q_PROPERTY(bool spatial READ spatial WRITE setSpatial NOTIFY spatialChanged)
    // Les fenêtres Nashi cachent leurs boutons : Spatial les dispose
    Q_PROPERTY(bool managedWindows READ managedWindows NOTIFY spatialChanged)
    Q_PROPERTY(bool autoHideBars READ autoHideBars WRITE setAutoHideBars NOTIFY autoHideBarsChanged)
    // Une application ouverte va dans l’espace de sa famille
    Q_PROPERTY(bool autoSpaces READ autoSpaces WRITE setAutoSpaces NOTIFY autoSpacesChanged)
    // Nashi Flow prend les couleurs de l'aube, du jour et du soir
    Q_PROPERTY(bool skyFollowsHour READ skyFollowsHour WRITE setSkyFollowsHour NOTIFY skyFollowsHourChanged)
    Q_PROPERTY(bool desktopClock READ desktopClock WRITE setDesktopClock NOTIFY desktopClockChanged)
    // Le robot Airi à côté de la barre « Demande »
    Q_PROPERTY(bool airiAvatar READ airiAvatar WRITE setAiriAvatar NOTIFY airiAvatarChanged)
    // Airi dit les notifications dans une bulle (sinon : pastille en haut)
    Q_PROPERTY(bool airiNotifications READ airiNotifications WRITE setAiriNotifications NOTIFY airiNotificationsChanged)
    // L'écran de chargement de la session (nashi-splash)
    Q_PROPERTY(bool sessionSplash READ sessionSplash WRITE setSessionSplash NOTIFY sessionSplashChanged)
    // Ce qu'Airi dit d'elle-même : « silent », « discreet » ou « chatty »
    Q_PROPERTY(QString airiPresence READ airiPresence WRITE setAiriPresence NOTIFY airiPresenceChanged)
    // Bas de l'écran : "bar" (barre « Demande ») ou "dock"
    Q_PROPERTY(QString bottomStyle READ bottomStyle WRITE setBottomStyle NOTIFY bottomStyleChanged)
    // Haut de l'écran : "vision" (panneau Nashi Vision) ou "classic" (barre
    // avec espaces, horloge et icônes)
    Q_PROPERTY(QString topStyle READ topStyle WRITE setTopStyle NOTIFY topStyleChanged)
    // Barre et dock aussi sur les écrans secondaires
    Q_PROPERTY(bool allScreens READ allScreens WRITE setAllScreens NOTIFY allScreensChanged)
    Q_PROPERTY(int dockSize READ dockSize WRITE setDockSize NOTIFY dockSizeChanged)
    // Dock : visibilité, bord de l'écran, mode panneau, apps ouvertes
    Q_PROPERTY(QString dockMode READ dockMode WRITE setDockMode NOTIFY dockModeChanged)
    Q_PROPERTY(QString dockPosition READ dockPosition WRITE setDockPosition NOTIFY dockPositionChanged)
    Q_PROPERTY(bool dockExtend READ dockExtend WRITE setDockExtend NOTIFY dockExtendChanged)
    Q_PROPERTY(bool dockShowRunning READ dockShowRunning WRITE setDockShowRunning NOTIFY dockShowRunningChanged)
    // Indicateur CPU et mémoire dans la barre du haut
    Q_PROPERTY(bool monitorTray READ monitorTray WRITE setMonitorTray NOTIFY monitorTrayChanged)
    Q_PROPERTY(bool doNotDisturb READ doNotDisturb WRITE setDoNotDisturb NOTIFY doNotDisturbChanged)
    Q_PROPERTY(bool notificationBanners READ notificationBanners WRITE setNotificationBanners NOTIFY notificationBannersChanged)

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

    bool calmInterface() const;
    void setCalmInterface(bool calm);

    bool reduceTransparency() const;
    void setReduceTransparency(bool reduce);

    bool reduceMotion() const;
    void setReduceMotion(bool reduce);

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
    bool autoSpaces() const;
    void setAutoSpaces(bool enabled);
    bool skyFollowsHour() const { return m_skyFollowsHour; }
    void setSkyFollowsHour(bool follows);
    bool desktopClock() const;
    void setDesktopClock(bool visible);
    bool airiAvatar() const;
    void setAiriAvatar(bool visible);
    bool airiNotifications() const;
    void setAiriNotifications(bool spoken);
    bool sessionSplash() const;
    void setSessionSplash(bool shown);
    QString airiPresence() const;
    void setAiriPresence(const QString &presence);
    QString bottomStyle() const;
    void setBottomStyle(const QString &value);
    QString topStyle() const;
    void setTopStyle(const QString &value);
    bool allScreens() const { return m_allScreens; }
    void setAllScreens(bool all);
    int dockSize() const;
    void setDockSize(int size);
    QString dockMode() const;
    void setDockMode(const QString &mode);
    QString dockPosition() const;
    void setDockPosition(const QString &position);
    bool dockExtend() const;
    void setDockExtend(bool extend);
    bool dockShowRunning() const;
    void setDockShowRunning(bool show);
    bool monitorTray() const;
    void setMonitorTray(bool show);
    bool doNotDisturb() const;
    void setDoNotDisturb(bool enabled);
    bool notificationBanners() const;
    void setNotificationBanners(bool enabled);

    Q_INVOKABLE void setAutoMode();
    Q_INVOKABLE void setLightMode();
    Q_INVOKABLE void setDarkMode();
    Q_INVOKABLE void cycleMode();

    // Accents proposés : lilac, mint, rose, sky, sun
    Q_INVOKABLE QStringList palettes() const;

    Q_INVOKABLE void applyNashiThemeToApps();
    // Un compte qui n'a encore aucune couleur KDE reçoit celles de Nashi
    void themeAppsOnFirstStart();

signals:
    void modeChanged();
    void darkChanged();
    void autoHoursChanged();
    void paletteChanged();
    void wallpaperChanged();
    void calmInterfaceChanged();
    void reduceTransparencyChanged();
    void reduceMotionChanged();
    void autoHideBarsChanged();
    void autoSpacesChanged();
    void skyFollowsHourChanged();
    void desktopClockChanged();
    void airiAvatarChanged();
    void airiNotificationsChanged();
    void airiPresenceChanged();
    void sessionSplashChanged();
    void spatialChanged();
    void bottomStyleChanged();
    void topStyleChanged();
    void allScreensChanged();
    void dockSizeChanged();
    void dockModeChanged();
    void dockPositionChanged();
    void dockExtendChanged();
    void dockShowRunningChanged();
    void monitorTrayChanged();
    void doNotDisturbChanged();
    void notificationBannersChanged();

private:
    QString m_mode = QStringLiteral("dark");
    QString m_palette = QStringLiteral("lilac");

    bool m_dark = false;
    int m_lightHour = 7;
    int m_darkHour = 19;
    QTimer m_clock;

    QString m_wallpaper;
    bool m_calmInterface = false;
    bool m_reduceTransparency = false;
    bool m_reduceMotion = false;
    bool m_autoHideBars = true;
    bool m_autoSpaces = true;
    bool m_skyFollowsHour = false;
    bool m_desktopClock = true;
    bool m_airiAvatar = true;
    bool m_airiNotifications = true;
    bool m_sessionSplash = true;
    QString m_airiPresence = QStringLiteral("discreet");
    bool m_spatial = true;
    QString m_bottomStyle = QStringLiteral("bar");
    QString m_topStyle = QStringLiteral("vision");
    bool m_allScreens = true;
    int m_dockSize = 48;
    QString m_dockMode = QStringLiteral("always");
    QString m_dockPosition = QStringLiteral("bottom");
    bool m_dockExtend = false;
    bool m_dockShowRunning = true;
    bool m_monitorTray = false;
    bool m_doNotDisturb = false;
    bool m_notificationBanners = true;

    QFileSystemWatcher m_watcher;
    QString m_settingsPath;

    static QString normalizePalette(const QString &palette);

    void loadSettings();
    void watchSettings();
    void reloadFromDisk();
    void saveSettings();
    void updateEffectiveTheme(bool applyToSystem = false);
    void applyGtkTheme();
    void applyFirefoxTheme();
};

#endif // THEMEMANAGER_H