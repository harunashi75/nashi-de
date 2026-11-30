#include "thememanager.h"

#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QStyleHints>

ThemeManager::ThemeManager(QObject *parent)
    : QObject(parent)
{
    loadSettings();
    updateEffectiveTheme();
    watchSettings();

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

// Changement venu d'un autre processus Nashi : on suit, sans
// réappliquer le schéma KDE (celui qui a changé le thème l'a fait).
void ThemeManager::reloadFromDisk()
{
    const QString oldMode = m_mode;
    const QString oldPalette = m_palette;

    loadSettings();

    if (m_palette != oldPalette)
        emit paletteChanged();

    if (m_mode != oldMode) {
        emit modeChanged();
        updateEffectiveTheme();
    }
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

    auto *proc = new QProcess(this);

    connect(
        proc,
        &QProcess::finished,
        this,
        [proc, colorScheme](int exitCode, QProcess::ExitStatus status)
        {
            proc->deleteLater();

            if (status != QProcess::NormalExit || exitCode != 0) {
                qWarning()
                    << "Nashi ThemeManager: plasma-apply-colorscheme"
                    << colorScheme << "a échoué:"
                    << proc->readAllStandardError().trimmed();
            }
        }
    );

    connect(
        proc,
        &QProcess::errorOccurred,
        this,
        [proc](QProcess::ProcessError error)
        {
            if (error != QProcess::FailedToStart)
                return;

            qWarning()
                << "Nashi ThemeManager: plasma-apply-colorscheme"
                << "introuvable";

            proc->deleteLater();
        }
    );

    proc->start(
        QStringLiteral("plasma-apply-colorscheme"),
        { colorScheme }
    );
}