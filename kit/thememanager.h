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

public:
    explicit ThemeManager(QObject *parent = nullptr);

    QString mode() const;
    void setMode(const QString &mode);

    bool dark() const;

    QString palette() const;
    void setPalette(const QString &palette);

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

private:
    QString m_mode = QStringLiteral("auto");
    QString m_palette = QStringLiteral("bubblegum");

    bool m_dark = false;

    QFileSystemWatcher m_watcher;
    QString m_settingsPath;

    void loadSettings();
    void watchSettings();
    void reloadFromDisk();
    void saveSettings();
    void updateEffectiveTheme(bool applyToSystem = false);
};

#endif // THEMEMANAGER_H