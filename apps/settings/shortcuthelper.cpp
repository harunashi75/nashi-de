#include "shortcuthelper.h"

#include <KConfig>
#include <KConfigGroup>
#include <KGlobalAccel>
#include <KGlobalShortcutInfo>

#include <QKeySequence>
#include <QSettings>

namespace
{
// Aucun raccourci personnel par défaut (voir ShortcutManager du shell)
constexpr auto DefaultLauncherShortcut = "";
constexpr auto SystemLauncherComponent = "plasmashell";
constexpr auto SystemLauncherAction = "activate application launcher";

QSettings nashiSettings()
{
    return QSettings(QStringLiteral("Nashi"), QStringLiteral("NashiDesktop"));
}
}

ShortcutHelper::ShortcutHelper(QObject *parent)
    : QObject(parent)
{
    m_launcherShortcut = nashiSettings()
        .value(QStringLiteral("shortcuts/launcher"),
               QString::fromLatin1(DefaultLauncherShortcut))
        .toString();
}

QString ShortcutHelper::launcherShortcut() const
{
    return m_launcherShortcut;
}

void ShortcutHelper::setLauncherShortcut(const QString &shortcut)
{
    const QKeySequence sequence(shortcut, QKeySequence::PortableText);

    // Vide : pas de raccourci personnel
    if (!shortcut.isEmpty() && sequence.isEmpty())
        return;

    const QString text = sequence.toString(QKeySequence::PortableText);

    if (text == m_launcherShortcut)
        return;

    m_launcherShortcut = text;

    // Le shell surveille ce fichier et réserve la touche tout de suite
    QSettings settings = nashiSettings();
    settings.setValue(QStringLiteral("shortcuts/launcher"), text);
    settings.sync();

    emit launcherShortcutChanged();
}

void ShortcutHelper::resetLauncherShortcut()
{
    setLauncherShortcut(QString::fromLatin1(DefaultLauncherShortcut));
}

QString ShortcutHelper::systemLauncherKeys() const
{
    // kglobalshortcutsrc : « actuelles,par défaut,nom », touches séparées
    // par des tabulations
    const KConfig config(QStringLiteral("kglobalshortcutsrc"), KConfig::NoGlobals);
    const QString entry = config.group(QString::fromLatin1(SystemLauncherComponent))
        .readEntry(SystemLauncherAction, QString());
    const QString current = entry.isEmpty()
        ? QStringLiteral("Meta\tAlt+F1")
        : entry.section(QLatin1Char(','), 0, 0);

    QStringList keys;
    for (const QString &key : current.split(QLatin1Char('\t'), Qt::SkipEmptyParts)) {
        if (key != QLatin1String("none"))
            keys.append(displayText(key));
    }
    return keys.join(QStringLiteral(" ou "));
}

QString ShortcutHelper::sequenceFromKey(int key, int modifiers) const
{
    switch (key) {
    case Qt::Key_Control:
    case Qt::Key_Shift:
    case Qt::Key_Alt:
    case Qt::Key_Meta:
    case Qt::Key_AltGr:
    case Qt::Key_Super_L:
    case Qt::Key_Super_R:
    case Qt::Key_unknown:
        return {};
    default:
        break;
    }

    // Pavé numérique : sans importance pour un raccourci
    const auto mods = Qt::KeyboardModifiers(modifiers) & ~Qt::KeypadModifier;

    return QKeySequence(QKeyCombination(mods, Qt::Key(key)))
        .toString(QKeySequence::PortableText);
}

QString ShortcutHelper::displayText(const QString &sequence) const
{
    return QKeySequence(sequence, QKeySequence::PortableText)
        .toString(QKeySequence::NativeText);
}

QString ShortcutHelper::conflictFor(const QString &sequence) const
{
    const QKeySequence keys(sequence, QKeySequence::PortableText);

    if (keys.isEmpty())
        return {};

    const QList<KGlobalShortcutInfo> owners =
        KGlobalAccel::globalShortcutsByKey(keys, KGlobalAccel::Equal);

    for (const KGlobalShortcutInfo &owner : owners) {
        if (owner.componentUniqueName() == QLatin1String("nashi-desktop")
            && owner.uniqueName() == QLatin1String("toggle-launcher")) {
            continue;
        }

        // Touches standard du lanceur : elles l'ouvrent déjà
        if (owner.componentUniqueName() == QLatin1String(SystemLauncherComponent)
            && owner.uniqueName() == QLatin1String(SystemLauncherAction)) {
            return QStringLiteral("l’ouverture standard du lanceur");
        }

        return QStringLiteral("%1 — %2")
            .arg(owner.friendlyName(), owner.componentFriendlyName());
    }

    return {};
}
