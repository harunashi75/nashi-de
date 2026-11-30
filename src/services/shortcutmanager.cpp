#include "shortcutmanager.h"

#include <KGlobalAccel>

#include <QAction>
#include <QDebug>
#include <QKeySequence>
#include <QSettings>

namespace
{
constexpr auto DefaultLauncherShortcut = "Ctrl+Space";

// Mêmes pas que plasma-pa
constexpr int VolumeStep = 5;
constexpr int VolumeSmallStep = 1;
}

ShortcutManager::ShortcutManager(QObject *parent)
    : QObject(parent)
{
    QSettings settings;

    registerVolumeAction(
        QStringLiteral("increase_volume"),
        QStringLiteral("Increase Volume"),
        QKeySequence(Qt::Key_VolumeUp)
    );
    registerVolumeAction(
        QStringLiteral("decrease_volume"),
        QStringLiteral("Decrease Volume"),
        QKeySequence(Qt::Key_VolumeDown)
    );
    registerVolumeAction(
        QStringLiteral("increase_volume_small"),
        QStringLiteral("Increase Volume by 1%"),
        QKeySequence(Qt::ShiftModifier | Qt::Key_VolumeUp)
    );
    registerVolumeAction(
        QStringLiteral("decrease_volume_small"),
        QStringLiteral("Decrease Volume by 1%"),
        QKeySequence(Qt::ShiftModifier | Qt::Key_VolumeDown)
    );
    registerVolumeAction(
        QStringLiteral("mute"),
        QStringLiteral("Mute"),
        QKeySequence(Qt::Key_VolumeMute)
    );

    m_launcherShortcut =
        settings.value(
            QStringLiteral("shortcuts/launcher"),
            QString::fromLatin1(DefaultLauncherShortcut)
        ).toString();

    const QKeySequence sequence(
        m_launcherShortcut,
        QKeySequence::PortableText
    );

    if (sequence.isEmpty()) {
        qWarning()
            << "Nashi Shortcuts: raccourci invalide :"
            << m_launcherShortcut;

        return;
    }

    m_launcherAction = new QAction(
        QStringLiteral("Ouvrir la Library"),
        this
    );

    m_launcherAction->setObjectName(
        QStringLiteral("toggle-launcher")
    );

    // Composant affiché dans Réglages système > Raccourcis
    m_launcherAction->setProperty(
        "componentName",
        QStringLiteral("nashi-desktop")
    );

    m_launcherAction->setProperty(
        "componentDisplayName",
        QStringLiteral("Nashi")
    );

    connect(
        m_launcherAction,
        &QAction::triggered,
        this,
        &ShortcutManager::launcherRequested
    );

    if (!KGlobalAccel::self()->setGlobalShortcut(
            m_launcherAction,
            sequence
        )) {
        qWarning()
            << "Nashi Shortcuts: impossible de réserver"
            << m_launcherShortcut;
    }
}

QString ShortcutManager::launcherShortcut() const
{
    return m_launcherShortcut;
}

void ShortcutManager::registerVolumeAction(
    const QString &name,
    const QString &text,
    const QKeySequence &defaultKey
)
{
    auto *action = new QAction(text, this);

    action->setObjectName(name);
    action->setProperty("componentName", QStringLiteral("kmix"));
    action->setProperty(
        "componentDisplayName",
        QStringLiteral("Audio Volume")
    );

    int step = 0;

    if (name == QLatin1String("increase_volume"))
        step = VolumeStep;
    else if (name == QLatin1String("decrease_volume"))
        step = -VolumeStep;
    else if (name == QLatin1String("increase_volume_small"))
        step = VolumeSmallStep;
    else if (name == QLatin1String("decrease_volume_small"))
        step = -VolumeSmallStep;

    connect(action, &QAction::triggered, this, [this, step]() {
        if (step == 0)
            emit muteToggleRequested();
        else
            emit volumeStepRequested(step);
    });

    // Autoloading : la touche déjà enregistrée par l'utilisateur
    // (kglobalshortcutsrc) l'emporte sur celle par défaut.
    if (!KGlobalAccel::self()->setGlobalShortcut(action, defaultKey)) {
        qWarning()
            << "Nashi Shortcuts: impossible de réserver" << name;
    }
}
