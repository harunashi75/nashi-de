#include "thememanager.h"

#include <QGuiApplication>
#include <QProcess>
#include <QSettings>
#include <QStyleHints>

ThemeManager::ThemeManager(QObject *parent)
    : QObject(parent)
{
    loadSettings();
    updateEffectiveTheme();

    if (QGuiApplication::styleHints()) {
        connect(
            QGuiApplication::styleHints(),
            &QStyleHints::colorSchemeChanged,
            this,
            [this]()
            {
                if (m_mode == QStringLiteral("auto"))
                    updateEffectiveTheme();
            }
        );
    }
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
    const QString normalized =
        palette.trimmed().toLower();

    if (
        normalized != QStringLiteral("bubblegum")
        && normalized != QStringLiteral("mint")
        && normalized != QStringLiteral("sky")
    ) {
        return;
    }

    if (m_palette == normalized)
        return;

    m_palette = normalized;

    saveSettings();

    emit paletteChanged();
}

void ThemeManager::setBubblegumPalette()
{
    setPalette(QStringLiteral("bubblegum"));
}

void ThemeManager::setMintPalette()
{
    setPalette(QStringLiteral("mint"));
}

void ThemeManager::setSkyPalette()
{
    setPalette(QStringLiteral("sky"));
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

void ThemeManager::loadSettings()
{
    QSettings settings(
        QStringLiteral("Nashi"),
        QStringLiteral("NashiDesktop")
    );

    const QString savedMode =
        settings.value(
            QStringLiteral("appearance/mode"),
            QStringLiteral("auto")
        ).toString().toLower();

    if (
        savedMode == QStringLiteral("auto")
        || savedMode == QStringLiteral("light")
        || savedMode == QStringLiteral("dark")
    ) {
        m_mode = savedMode;
    } else {
        m_mode = QStringLiteral("auto");
    }

    const QString savedPalette =
        settings.value(
            QStringLiteral("appearance/palette"),
            QStringLiteral("bubblegum")
        ).toString().toLower();

    if (
        savedPalette == QStringLiteral("bubblegum")
        || savedPalette == QStringLiteral("mint")
        || savedPalette == QStringLiteral("sky")
    ) {
        m_palette = savedPalette;
    } else {
        m_palette = QStringLiteral("bubblegum");
    }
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
        shouldBeDark =
            QGuiApplication::styleHints()
            && QGuiApplication::styleHints()->colorScheme()
                == Qt::ColorScheme::Dark;
    }

    const bool changed =
        m_dark != shouldBeDark;

    m_dark = shouldBeDark;

    if (applyToSystem)
        applyNashiThemeToApps();

    if (changed)
        emit darkChanged();
}

void ThemeManager::applyNashiThemeToApps()
{
    const QString colorScheme =
        m_dark
            ? QStringLiteral("NashiDark")
            : QStringLiteral("NashiLight");

    QProcess::startDetached(
        QStringLiteral("plasma-apply-colorscheme"),
        QStringList() << colorScheme
    );

    QProcess::startDetached(
        QStringLiteral("kwriteconfig6"),
        QStringList()
            << QStringLiteral("--file")
            << QStringLiteral("kwinrc")
            << QStringLiteral("--group")
            << QStringLiteral("Plugins")
            << QStringLiteral("--key")
            << QStringLiteral("blurEnabled")
            << QStringLiteral("true")
    );

    QProcess::startDetached(
        QStringLiteral("qdbus6"),
        QStringList()
            << QStringLiteral("org.kde.KWin")
            << QStringLiteral("/KWin")
            << QStringLiteral("reconfigure")
    );
}