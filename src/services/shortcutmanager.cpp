#include "shortcutmanager.h"

#include <KGlobalAccel>

#include <QAction>
#include <QDebug>
#include <QKeySequence>
#include <QSettings>

namespace
{
constexpr auto DefaultLauncherShortcut = "Ctrl+Space";
}

ShortcutManager::ShortcutManager(QObject *parent)
    : QObject(parent)
{
    QSettings settings;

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
