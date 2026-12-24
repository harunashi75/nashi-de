#include "shortcutmanager.h"

#include "controls/powerpolicy.h"

#include <KGlobalAccel>
#include <KGlobalShortcutInfo>

#include <QAction>
#include <QDebug>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusReply>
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

// Action « Ouvrir la ligne » de KDE (composant plasmashell) : Nashi la
// reprend hors Plasma, avec les touches choisies par l'utilisateur.
constexpr auto SystemLauncherComponent = "plasmashell";
constexpr auto SystemLauncherAction = "activate application launcher";

// Mêmes pas que plasma-pa
constexpr int VolumeStep = 5;
constexpr int VolumeSmallStep = 1;

// Version des touches posées par applyNashiKeys()
constexpr int NashiKeysVersion = 2;

QDBusMessage globalAccel(const QString &path, const QString &interface, const QString &method,
    const QVariantList &arguments = {})
{
    QDBusMessage message =
        QDBusMessage::createMethodCall(QStringLiteral("org.kde.kglobalaccel"), path, interface, method);
    message.setArguments(arguments);
    return QDBusConnection::sessionBus().call(message, QDBus::Block, 3000);
}

bool setKeys(const KGlobalShortcutInfo &action, const QList<QKeySequence> &keys)
{
    const QStringList id { action.componentUniqueName(), action.uniqueName(),
        action.componentFriendlyName(), action.friendlyName() };
    return globalAccel(QStringLiteral("/kglobalaccel"), QStringLiteral("org.kde.KGlobalAccel"),
        QStringLiteral("setForeignShortcutKeys"), { id, QVariant::fromValue(keys) })
        .type() != QDBusMessage::ErrorMessage;
}

// Ajoute une touche à une action, après l'avoir retirée à qui la tenait
bool giveKey(const QString &component, const QString &action, const QKeySequence &key)
{
    const QDBusReply<QDBusObjectPath> path = globalAccel(QStringLiteral("/kglobalaccel"),
        QStringLiteral("org.kde.KGlobalAccel"), QStringLiteral("getComponent"), { component });
    if (!path.isValid())
        return false;

    const QDBusReply<QList<KGlobalShortcutInfo>> infos = globalAccel(path.value().path(),
        QStringLiteral("org.kde.kglobalaccel.Component"), QStringLiteral("allShortcutInfos"));
    if (!infos.isValid())
        return false;

    for (const KGlobalShortcutInfo &info : infos.value()) {
        if (info.uniqueName() != action)
            continue;

        const QDBusReply<QList<KGlobalShortcutInfo>> owners = globalAccel(QStringLiteral("/kglobalaccel"),
            QStringLiteral("org.kde.KGlobalAccel"), QStringLiteral("globalShortcutsByKey"),
            { QVariant::fromValue(key), QVariant::fromValue(KGlobalAccel::Equal) });
        if (!owners.isValid())
            return false;
        for (const KGlobalShortcutInfo &owner : owners.value()) {
            if (owner.componentUniqueName() == component && owner.uniqueName() == action)
                continue;
            QList<QKeySequence> left = owner.keys();
            left.removeAll(key);
            setKeys(owner, left);
        }

        QList<QKeySequence> keys = info.keys();
        keys.removeIf([](const QKeySequence &known) { return known.isEmpty(); });
        if (!keys.contains(key))
            keys.append(key);
        return setKeys(info, keys);
    }

    return false;
}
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
        registerAppActions();
        registerSpaceActions();
        // Sans PowerDevil, les touches de luminosité n'ont plus personne
        if (!PowerPolicy::powerDevilInstalled())
            registerBrightnessActions();
    }

    registerLauncherAction();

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

    if (!plasmaRunning)
        applyNashiKeys();
}

void ShortcutManager::registerAppActions()
{
    struct App {
        const char *id;
        QString label;
        const char *desktopId;
    };
    const App apps[] = {
        {"open-terminal", tr("Ouvrir le Terminal"), "org.nashi.Terminal"},
        {"open-files", tr("Ouvrir Lieux"), "org.nashi.Places"},
        {"open-settings", tr("Ouvrir les Réglages"), "org.nashi.Settings"},
    };
    for (const App &app : apps) {
        auto *action = new QAction(app.label, this);
        action->setObjectName(QString::fromLatin1(app.id));
        action->setProperty("componentName", QStringLiteral("nashi-desktop"));
        action->setProperty("componentDisplayName", QStringLiteral("Nashi"));
        action->setAutoRepeat(false);
        connect(action, &QAction::triggered, this,
            [this, id = QString::fromLatin1(app.desktopId)] { emit appRequested(id); });
        // Sans touche ici : applyNashiKeys() la pose, en la libérant
        KGlobalAccel::self()->setGlobalShortcut(action, QList<QKeySequence> {});
    }
}

void ShortcutManager::registerSpaceActions()
{
    struct Space {
        const char *id;
        QString label;
        int step;
        bool carry;
    };
    const Space spaces[] = {
        {"space-left", tr("Espace précédent"), -1, false},
        {"space-right", tr("Espace suivant"), 1, false},
        {"space-carry-left", tr("Emporter la fenêtre dans l’espace précédent"), -1, true},
        {"space-carry-right", tr("Emporter la fenêtre dans l’espace suivant"), 1, true},
    };
    for (const Space &space : spaces) {
        auto *action = new QAction(space.label, this);
        action->setObjectName(QString::fromLatin1(space.id));
        action->setProperty("componentName", QStringLiteral("nashi-desktop"));
        action->setProperty("componentDisplayName", QStringLiteral("Nashi"));
        action->setAutoRepeat(false);
        connect(action, &QAction::triggered, this,
            [this, step = space.step, carry = space.carry] { emit spaceStepRequested(step, carry); });
        // Les touches sont à KWin : applyNashiKeys() les reprend
        KGlobalAccel::self()->setGlobalShortcut(action, QList<QKeySequence> {});
    }
}

void ShortcutManager::applyNashiKeys()
{
    QSettings settings(QStringLiteral("Nashi"), QStringLiteral("NashiDesktop"));
    const int applied = settings.value(QStringLiteral("shortcuts/keys")).toInt();
    if (applied >= NashiKeysVersion)
        return;

    qDBusRegisterMetaType<QKeySequence>();
    qDBusRegisterMetaType<QList<QKeySequence>>();
    qDBusRegisterMetaType<KGlobalShortcutInfo>();
    qDBusRegisterMetaType<QList<KGlobalShortcutInfo>>();
    qDBusRegisterMetaType<KGlobalAccel::MatchType>();

    const QString shell = QStringLiteral("nashi-desktop");
    const QString kwin = QStringLiteral("kwin");
    const auto meta = [](Qt::Key key) { return QKeySequence(Qt::MetaModifier | key); };

    // Chaque version ne pose que ses nouvelles touches : les choix faits
    // depuis dans les Réglages restent
    bool done = true;
    if (applied < 1) {
        done &= giveKey(shell, QStringLiteral("open-terminal"), meta(Qt::Key_Return));
        done &= giveKey(shell, QStringLiteral("open-files"), meta(Qt::Key_E));
        done &= giveKey(shell, QStringLiteral("open-settings"), meta(Qt::Key_I));
        done &= giveKey(kwin, QStringLiteral("Window Close"), meta(Qt::Key_Q));
        done &= giveKey(kwin, QStringLiteral("Window Maximize"), meta(Qt::Key_Up));
        done &= giveKey(kwin, QStringLiteral("Window Minimize"), meta(Qt::Key_Down));
        // En disposition US, Maj+chiffre arrive comme le symbole : les deux
        static const Qt::Key symbols[] = {Qt::Key_Exclam, Qt::Key_At, Qt::Key_NumberSign, Qt::Key_Dollar,
            Qt::Key_Percent, Qt::Key_AsciiCircum, Qt::Key_Ampersand, Qt::Key_Asterisk, Qt::Key_ParenLeft};
        for (int i = 1; i <= 9; ++i) {
            const QString action = QStringLiteral("Window to Desktop %1").arg(i);
            done &= giveKey(kwin, action, QKeySequence(Qt::MetaModifier | Qt::ShiftModifier | Qt::Key(Qt::Key_0 + i)));
            done &= giveKey(kwin, action, meta(symbols[i - 1]));
        }
    }
    if (applied < 2) {
        // KWin s'arrête au dernier espace ; celles-ci en ouvrent un
        const auto arrow = [](Qt::Key key, bool shift) {
            return QKeySequence(Qt::MetaModifier | Qt::ControlModifier | (shift ? Qt::ShiftModifier : Qt::NoModifier) | key);
        };
        done &= giveKey(shell, QStringLiteral("space-left"), arrow(Qt::Key_Left, false));
        done &= giveKey(shell, QStringLiteral("space-right"), arrow(Qt::Key_Right, false));
        done &= giveKey(shell, QStringLiteral("space-carry-left"), arrow(Qt::Key_Left, true));
        done &= giveKey(shell, QStringLiteral("space-carry-right"), arrow(Qt::Key_Right, true));
    }

    // Un service absent au démarrage : on réessaiera à la prochaine session
    if (done)
        settings.setValue(QStringLiteral("shortcuts/keys"), NashiKeysVersion);
    else
        qWarning() << "Nashi Shortcuts: certaines touches n’ont pas pu être posées";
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
        // Calme : jamais de fenêtre ; copiée et gardée dans Images
        {"screenshot", tr("Capturer l’écran"), {QKeySequence(Qt::Key_Print)},
            {QStringLiteral("-b"), QStringLiteral("-c"), QStringLiteral("-k"), QStringLiteral("-f")}},
        {"screenshot-region", tr("Capturer une zone"),
            {QKeySequence(Qt::MetaModifier | Qt::ShiftModifier | Qt::Key_S),
                QKeySequence(Qt::MetaModifier | Qt::ShiftModifier | Qt::Key_Print)},
            {QStringLiteral("-b"), QStringLiteral("-c"), QStringLiteral("-k"), QStringLiteral("-r")}},
        {"screenshot-window", tr("Capturer la fenêtre active"),
            {QKeySequence(Qt::MetaModifier | Qt::Key_Print)},
            {QStringLiteral("-b"), QStringLiteral("-c"), QStringLiteral("-k"), QStringLiteral("-a")}},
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
    registerVolumeAction(QStringLiteral("increase_volume"), QStringLiteral("Increase Volume"),
        QKeySequence(Qt::Key_VolumeUp));
    registerVolumeAction(QStringLiteral("decrease_volume"), QStringLiteral("Decrease Volume"),
        QKeySequence(Qt::Key_VolumeDown));
    registerVolumeAction(QStringLiteral("increase_volume_small"), QStringLiteral("Increase Volume by 1%"),
        QKeySequence(Qt::ShiftModifier | Qt::Key_VolumeUp));
    registerVolumeAction(QStringLiteral("decrease_volume_small"), QStringLiteral("Decrease Volume by 1%"),
        QKeySequence(Qt::ShiftModifier | Qt::Key_VolumeDown));
    registerVolumeAction(QStringLiteral("mute"), QStringLiteral("Mute"), QKeySequence(Qt::Key_VolumeMute));
}

void ShortcutManager::registerBrightnessActions()
{
    // Mêmes actions que PowerDevil (composant org_kde_powerdevil) : les
    // touches choisies sous Plasma restent valables, et rien n'est pris
    // à PowerDevil s'il est installé plus tard (il les reprend).
    struct Action {
        const char *id;
        QKeySequence key;
        int step;
    };
    const Action actions[] = {
        {"Increase Screen Brightness", QKeySequence(Qt::Key_MonBrightnessUp), 5},
        {"Decrease Screen Brightness", QKeySequence(Qt::Key_MonBrightnessDown), -5},
        {"Increase Screen Brightness Small", QKeySequence(Qt::ShiftModifier | Qt::Key_MonBrightnessUp), 1},
        {"Decrease Screen Brightness Small", QKeySequence(Qt::ShiftModifier | Qt::Key_MonBrightnessDown), -1},
    };
    for (const auto &shortcut : actions) {
        auto *action = new QAction(QString::fromLatin1(shortcut.id), this);
        action->setObjectName(QString::fromLatin1(shortcut.id));
        action->setProperty("componentName", QStringLiteral("org_kde_powerdevil"));
        action->setProperty("componentDisplayName", QStringLiteral("Power Management"));
        connect(action, &QAction::triggered, this, [this, step = shortcut.step] { emit brightnessStepRequested(step); });
        if (!KGlobalAccel::self()->setGlobalShortcut(action, QList<QKeySequence>{shortcut.key}))
            qWarning() << "Nashi Shortcuts: impossible de réserver" << shortcut.id;
    }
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
    m_launcherAction = new QAction(tr("Ouvrir la ligne"), this);

    m_launcherAction->setObjectName(QStringLiteral("toggle-launcher"));

    // Composant affiché dans Réglages système > Raccourcis
    m_launcherAction->setProperty("componentName", QStringLiteral("nashi-desktop"));

    m_launcherAction->setProperty("componentDisplayName", QStringLiteral("Nashi"));

    connect(m_launcherAction, &QAction::triggered, this, &ShortcutManager::launcherRequested);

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
    KGlobalAccel::self()->setShortcut(m_launcherAction, wantedKeys, KGlobalAccel::NoAutoloading);

    const QList<QKeySequence> effective = KGlobalAccel::self()->shortcut(m_launcherAction);

    const QString effectiveText = effective.isEmpty()
        ? QString()
        : effective.first().toString(QKeySequence::PortableText);

    if (effectiveText != wanted) {
        qWarning() << "Nashi Shortcuts: impossible de réserver" << wanted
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

void ShortcutManager::registerVolumeAction(const QString &name, const QString &text,
    const QKeySequence &defaultKey)
{
    auto *action = new QAction(text, this);

    action->setObjectName(name);
    action->setProperty("componentName", QStringLiteral("kmix"));
    action->setProperty("componentDisplayName", QStringLiteral("Audio Volume"));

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
        qWarning() << "Nashi Shortcuts: impossible de réserver" << name;
    }
}
