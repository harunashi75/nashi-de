#include "shortcutmanager.h"

#include <KGlobalAccel>

#include <QAction>
#include <QDebug>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDir>
#include <QFileInfo>
#include <QKeySequence>
#include <QSettings>
#include <QStandardPaths>

namespace
{
// Aucun raccourci personnel par défaut : Ctrl+Space est la touche de
// fcitx5 pour basculer la saisie, et KWin l'intercepterait avant lui.
// Le lanceur s'ouvre avec les touches standard (Meta, Alt+F1).
constexpr auto DefaultLauncherShortcut = "";

// Action « Ouvrir le lanceur » de KDE (composant plasmashell) : Nashi la
// reprend hors Plasma, avec les touches choisies par l'utilisateur.
constexpr auto SystemLauncherComponent = "plasmashell";
constexpr auto SystemLauncherAction = "activate application launcher";

// Mêmes pas que plasma-pa
constexpr int VolumeStep = 5;
constexpr int VolumeSmallStep = 1;
}

ShortcutManager::ShortcutManager(bool clipboardHistoryAvailable, QObject *parent)
    : QObject(parent)
{
    // Sous une session Plasma, plasma-pa gère déjà ces touches : les
    // reprendre les volerait aux boutons de volume de KDE.
    const auto *bus = QDBusConnection::sessionBus().interface();
    const bool plasmaRunning = bus
        && bus->isServiceRegistered(QStringLiteral("org.kde.plasmashell"));

    if (!plasmaRunning) {
        registerVolumeActions();
        registerMediaActions();
        registerScreenshotActions();
        registerSystemLauncherAction();
        registerSpaceActions();
    }

    registerLauncherAction();

    auto *pulse = new QAction(tr("Ouvrir Pulse"), this);
    pulse->setObjectName(QStringLiteral("toggle-pulse"));
    pulse->setProperty("componentName", QStringLiteral("nashi-desktop"));
    pulse->setProperty("componentDisplayName", QStringLiteral("Nashi"));
    pulse->setAutoRepeat(false);
    connect(pulse, &QAction::triggered, this, &ShortcutManager::pulseRequested);
    KGlobalAccel::self()->setGlobalShortcut(pulse, QKeySequence(Qt::AltModifier | Qt::Key_P));

    auto *bottom = new QAction(tr("Basculer entre la barre « Demande » et le dock"), this);
    bottom->setObjectName(QStringLiteral("toggle-bottom-style"));
    bottom->setProperty("componentName", QStringLiteral("nashi-desktop"));
    bottom->setProperty("componentDisplayName", QStringLiteral("Nashi"));
    bottom->setAutoRepeat(false);
    connect(bottom, &QAction::triggered, this, &ShortcutManager::bottomStyleToggleRequested);
    KGlobalAccel::self()->setGlobalShortcut(bottom,
        QKeySequence(Qt::MetaModifier | Qt::ShiftModifier | Qt::Key_D));

    auto *top = new QAction(tr("Basculer entre le panneau Vision et la barre classique du haut"), this);
    top->setObjectName(QStringLiteral("toggle-top-style"));
    top->setProperty("componentName", QStringLiteral("nashi-desktop"));
    top->setProperty("componentDisplayName", QStringLiteral("Nashi"));
    top->setAutoRepeat(false);
    connect(top, &QAction::triggered, this, &ShortcutManager::topStyleToggleRequested);
    KGlobalAccel::self()->setGlobalShortcut(top,
        QKeySequence(Qt::MetaModifier | Qt::ShiftModifier | Qt::Key_T));

    auto *spatial = new QAction(tr("Activer ou désactiver Nashi Spatial"), this);
    spatial->setObjectName(QStringLiteral("toggle-spatial"));
    spatial->setProperty("componentName", QStringLiteral("nashi-desktop"));
    spatial->setProperty("componentDisplayName", QStringLiteral("Nashi"));
    spatial->setAutoRepeat(false);
    connect(spatial, &QAction::triggered, this, &ShortcutManager::spatialToggleRequested);
    KGlobalAccel::self()->setGlobalShortcut(spatial,
        QKeySequence(Qt::MetaModifier | Qt::ShiftModifier | Qt::Key_E));

    auto *focus = new QAction(tr("Spatial : Focus sur la fenêtre active"), this);
    focus->setObjectName(QStringLiteral("spatial-focus"));
    focus->setProperty("componentName", QStringLiteral("nashi-desktop"));
    focus->setProperty("componentDisplayName", QStringLiteral("Nashi"));
    focus->setAutoRepeat(false);
    connect(focus, &QAction::triggered, this, &ShortcutManager::spatialFocusRequested);
    KGlobalAccel::self()->setGlobalShortcut(focus,
        QKeySequence(Qt::MetaModifier | Qt::ShiftModifier | Qt::Key_F));

    struct SpatialAction {
        const char *id;
        QString label;
        Qt::Key key;
        int step;
    };
    const SpatialAction spatialActions[] = {
        {"spatial-grow", tr("Spatial : plus de place pour la fenêtre active"), Qt::Key_PageUp, 1},
        {"spatial-shrink", tr("Spatial : moins de place pour la fenêtre active"), Qt::Key_PageDown, -1},
        {"spatial-lock", tr("Spatial : verrouiller ou libérer la disposition"), Qt::Key_L, 0},
    };
    for (const auto &shortcut : spatialActions) {
        auto *action = new QAction(shortcut.label, this);
        action->setObjectName(QString::fromLatin1(shortcut.id));
        action->setProperty("componentName", QStringLiteral("nashi-desktop"));
        action->setProperty("componentDisplayName", QStringLiteral("Nashi"));
        action->setAutoRepeat(false);
        connect(action, &QAction::triggered, this, [this, step = shortcut.step] {
            if (step)
                emit spatialResizeRequested(step);
            else
                emit spatialLockRequested();
        });
        KGlobalAccel::self()->setGlobalShortcut(action,
            QKeySequence(Qt::MetaModifier | Qt::ShiftModifier | shortcut.key));
    }

    if (clipboardHistoryAvailable) {
        auto *action = new QAction(tr("Afficher l’historique du presse-papiers"), this);
        action->setObjectName(QStringLiteral("clipboard-history"));
        action->setProperty("componentName", QStringLiteral("nashi-desktop"));
        action->setProperty("componentDisplayName", QStringLiteral("Nashi"));
        connect(action, &QAction::triggered, this, &ShortcutManager::clipboardRequested);
        KGlobalAccel::self()->setGlobalShortcut(action, QKeySequence(Qt::MetaModifier | Qt::Key_V));
    }
}

// Meta+1 à Meta+9 : aller à l'espace 1 à 9. Alt+chiffre, pris par les
// navigateurs et les terminaux pour leurs onglets, resterait à eux.
// Sous Plasma, Meta+chiffre sert déjà au gestionnaire de tâches.
void ShortcutManager::registerSpaceActions()
{
    static const Qt::Key digits[] = {Qt::Key_1, Qt::Key_2, Qt::Key_3, Qt::Key_4, Qt::Key_5,
        Qt::Key_6, Qt::Key_7, Qt::Key_8, Qt::Key_9};

    for (int index = 0; index < 9; ++index) {
        auto *action = new QAction(tr("Aller à l’espace %1").arg(index + 1), this);
        action->setObjectName(QStringLiteral("go-to-space-%1").arg(index + 1));
        action->setProperty("componentName", QStringLiteral("nashi-desktop"));
        action->setProperty("componentDisplayName", QStringLiteral("Nashi"));
        action->setAutoRepeat(false);
        connect(action, &QAction::triggered, this, [this, index] { emit spaceRequested(index); });
        KGlobalAccel::self()->setGlobalShortcut(action, QKeySequence(Qt::MetaModifier | digits[index]));
    }
}

void ShortcutManager::registerScreenshotActions()
{
    // Sans Nashi Shot, les touches restent à l'outil déjà installé
    if (QStandardPaths::findExecutable(QStringLiteral("nashi-shot")).isEmpty())
        return;

    struct Action {
        const char *id;
        QString label;
        QList<QKeySequence> keys;
        QStringList arguments;
    };
    const Action actions[] = {
        {"screenshot", tr("Capturer l’écran"), {QKeySequence(Qt::Key_Print)}, {QStringLiteral("-f")}},
        {"screenshot-region", tr("Capturer une zone"),
            {QKeySequence(Qt::MetaModifier | Qt::ShiftModifier | Qt::Key_S),
                QKeySequence(Qt::MetaModifier | Qt::ShiftModifier | Qt::Key_Print)},
            {QStringLiteral("-r")}},
        {"screenshot-window", tr("Capturer la fenêtre active"),
            {QKeySequence(Qt::MetaModifier | Qt::Key_Print)}, {QStringLiteral("-a")}},
        {"screenshot-save", tr("Enregistrer l’écran sans ouvrir de fenêtre"),
            {QKeySequence(Qt::ShiftModifier | Qt::Key_Print)}, {QStringLiteral("-f"), QStringLiteral("-b")}},
    };
    for (const auto &shortcut : actions) {
        auto *action = new QAction(shortcut.label, this);
        action->setObjectName(QString::fromLatin1(shortcut.id));
        action->setProperty("componentName", QStringLiteral("nashi-desktop"));
        action->setProperty("componentDisplayName", QStringLiteral("Nashi"));
        action->setAutoRepeat(false);
        connect(action, &QAction::triggered, this,
            [this, arguments = shortcut.arguments] { emit screenshotRequested(arguments); });

        KGlobalAccel::self()->setDefaultShortcut(action, shortcut.keys);
        KGlobalAccel::self()->setShortcut(action, shortcut.keys);
        // Une touche prise par Spectacle laisse un raccourci vide, que KDE
        // mémorise : la reprendre dès qu'elle est libre
        if (KGlobalAccel::self()->shortcut(action).isEmpty()) {
            QList<QKeySequence> free;
            for (const auto &key : shortcut.keys) {
                if (KGlobalAccel::isGlobalShortcutAvailable(key))
                    free.append(key);
            }
            if (free.isEmpty())
                qWarning() << "Nashi Shortcuts: touches déjà prises pour" << shortcut.id;
            else
                KGlobalAccel::self()->setShortcut(action, free, KGlobalAccel::NoAutoloading);
        }
    }
}

void ShortcutManager::registerMediaActions()
{
    struct Action {
        const char *group;
        const char *id;
        const char *label;
        Qt::Key key;
        void (ShortcutManager::*signal)();
    };
    const Action actions[] = {
        {"kmix", "mic_mute", QT_TR_NOOP("Couper ou réactiver le micro"), Qt::Key_MicMute, &ShortcutManager::microphoneToggleRequested},
        {"mediacontrol", "playpausemedia", QT_TR_NOOP("Lire ou mettre en pause"), Qt::Key_MediaPlay, &ShortcutManager::mediaPlayPauseRequested},
        {"mediacontrol", "nextmedia", QT_TR_NOOP("Piste suivante"), Qt::Key_MediaNext, &ShortcutManager::mediaNextRequested},
        {"mediacontrol", "previousmedia", QT_TR_NOOP("Piste précédente"), Qt::Key_MediaPrevious, &ShortcutManager::mediaPreviousRequested},
        {"mediacontrol", "stopmedia", QT_TR_NOOP("Arrêter la lecture"), Qt::Key_MediaStop, &ShortcutManager::mediaStopRequested},
    };
    for (const auto &shortcut : actions) {
        auto *action = new QAction(tr(shortcut.label), this);
        action->setObjectName(QString::fromLatin1(shortcut.id));
        action->setProperty("componentName", QString::fromLatin1(shortcut.group));
        action->setProperty("componentDisplayName",
            shortcut.key == Qt::Key_MicMute ? QStringLiteral("Audio Volume") : tr("Multimédia"));
        action->setAutoRepeat(false);
        connect(action, &QAction::triggered, this, shortcut.signal);
        QList<QKeySequence> keys = {QKeySequence(shortcut.key)};
        if (shortcut.key == Qt::Key_MediaPlay)
            keys.append(QKeySequence(Qt::Key_MediaTogglePlayPause));
        if (!KGlobalAccel::self()->setGlobalShortcut(action, keys))
            qWarning() << "Nashi Shortcuts: impossible de réserver" << shortcut.id;
    }
}

void ShortcutManager::registerVolumeActions()
{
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
}

void ShortcutManager::registerSystemLauncherAction()
{
    auto *action = new QAction(QStringLiteral("Activate Application Launcher"), this);
    action->setObjectName(QString::fromLatin1(SystemLauncherAction));
    action->setProperty("componentName", QString::fromLatin1(SystemLauncherComponent));
    action->setProperty("componentDisplayName", QString::fromLatin1(SystemLauncherComponent));
    action->setAutoRepeat(false);
    connect(action, &QAction::triggered, this, &ShortcutManager::launcherRequested);

    // Meta seule : raccourci « modificateur seul », géré par KWin au
    // relâchement de la touche. Autoloading : les touches réglées dans
    // Plasma s'appliquent aussi à Nashi.
    const QList<QKeySequence> keys = {
        QKeySequence::fromString(QStringLiteral("Meta"), QKeySequence::PortableText),
        QKeySequence(Qt::AltModifier | Qt::Key_F1),
    };
    if (!KGlobalAccel::self()->setGlobalShortcut(action, keys))
        qWarning() << "Nashi Shortcuts: impossible de réserver" << SystemLauncherAction;
}

void ShortcutManager::registerLauncherAction()
{
    m_launcherAction = new QAction(
        tr("Ouvrir le lanceur"),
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

    // Enregistre l'action sans touche par défaut, puis applique celle
    // des réglages Nashi (aucune si l'utilisateur n'en a pas choisi).
    KGlobalAccel::self()->setDefaultShortcut(m_launcherAction, {});

    applyLauncherShortcut();
    watchSettings();
}

// Réglages partagés de Nashi : ~/.config/Nashi/NashiDesktop.conf,
// modifiés par l'app Réglages.
QString ShortcutManager::configuredLauncherShortcut() const
{
    QSettings settings(QStringLiteral("Nashi"), QStringLiteral("NashiDesktop"));
    settings.sync();

    const auto key = QStringLiteral("shortcuts/launcher");
    if (settings.contains(key))
        return settings.value(key).toString();

    // Ancien emplacement (~/.config/Nashi/Nashi.conf)
    return QSettings(QStringLiteral("Nashi"), QStringLiteral("Nashi"))
        .value(key, QString::fromLatin1(DefaultLauncherShortcut))
        .toString();
}

void ShortcutManager::applyLauncherShortcut()
{
    const QString wanted = configuredLauncherShortcut();
    const QKeySequence sequence(wanted, QKeySequence::PortableText);

    if (!wanted.isEmpty() && sequence.isEmpty()) {
        qWarning() << "Nashi Shortcuts: raccourci invalide :" << wanted;
        return;
    }

    const QList<QKeySequence> wantedKeys = sequence.isEmpty()
        ? QList<QKeySequence>{}
        : QList<QKeySequence>{ sequence };

    // Vide : libère la touche (l'ancien Ctrl+Space par défaut revient
    // ainsi à fcitx5). NoAutoloading : les réglages Nashi l'emportent
    // sur la valeur mémorisée par KDE. Toujours envoyé au démon :
    // shortcut() ne lit qu'une copie locale, vide au démarrage.
    KGlobalAccel::self()->setShortcut(
        m_launcherAction,
        wantedKeys,
        KGlobalAccel::NoAutoloading
    );

    const QList<QKeySequence> effective =
        KGlobalAccel::self()->shortcut(m_launcherAction);

    const QString effectiveText = effective.isEmpty()
        ? QString()
        : effective.first().toString(QKeySequence::PortableText);

    if (effectiveText != wanted) {
        qWarning()
            << "Nashi Shortcuts: impossible de réserver" << wanted
            << "(déjà utilisé ?), raccourci actuel :" << effectiveText;
    }

    if (m_launcherShortcut != effectiveText) {
        m_launcherShortcut = effectiveText;
        emit launcherShortcutChanged();
    }
}

void ShortcutManager::watchSettings()
{
    const QString path = QSettings(QStringLiteral("Nashi"), QStringLiteral("NashiDesktop")).fileName();
    const QString dir = QFileInfo(path).absolutePath();

    // QSettings remplace le fichier à chaque écriture : on surveille
    // aussi le dossier (même méthode que ThemeManager)
    QDir().mkpath(dir);
    m_watcher.addPath(dir);

    if (QFileInfo::exists(path))
        m_watcher.addPath(path);

    auto onChange = [this, path]()
    {
        if (QFileInfo::exists(path) && !m_watcher.files().contains(path))
            m_watcher.addPath(path);

        if (configuredLauncherShortcut() != m_launcherShortcut)
            applyLauncherShortcut();
    };

    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, onChange);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, onChange);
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
