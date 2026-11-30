#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include <QFileSystemWatcher>
#include <QObject>
#include <QString>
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

    // Fond d'écran : "" = fond Nashi (lavis de la palette),
    // "color:#rrggbb" = couleur unie, sinon chemin d'une image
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

public:
    explicit ThemeManager(QObject *parent = nullptr);

    QString mode() const;
    void setMode(const QString &mode);

    bool dark() const;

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

    Q_INVOKABLE void setAutoMode();
    Q_INVOKABLE void setLightMode();
    Q_INVOKABLE void setDarkMode();
    Q_INVOKABLE void cycleMode();

    Q_INVOKABLE void setBubblegumPalette();
    Q_INVOKABLE void setMintPalette();
    Q_INVOKABLE void setSkyPalette();

    Q_INVOKABLE void applyNashiThemeToApps();

signals:
    void modeChanged();
    void darkChanged();
    void paletteChanged();
    void wallpaperChanged();
    void calmInterfaceChanged();
    void reduceTransparencyChanged();
    void reduceMotionChanged();

private:
    QString m_mode = QStringLiteral("auto");
    QString m_palette = QStringLiteral("bubblegum");

    bool m_dark = false;

    QString m_wallpaper;
    bool m_calmInterface = false;
    bool m_reduceTransparency = false;
    bool m_reduceMotion = false;

    QFileSystemWatcher m_watcher;
    QString m_settingsPath;

    void loadSettings();
    void watchSettings();
    void reloadFromDisk();
    void saveSettings();
    void updateEffectiveTheme(bool applyToSystem = false);
};

#endif // THEMEMANAGER_H