#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include <QObject>
#include <QString>

class ThemeManager : public QObject
{
    Q_OBJECT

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

    void loadSettings();
    void saveSettings();
    void updateEffectiveTheme(bool applyToSystem = false);
};

#endif // THEMEMANAGER_H