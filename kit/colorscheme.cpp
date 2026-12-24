#include "colorscheme.h"

#include <KConfig>
#include <KConfigGroup>

#include <QCryptographicHash>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QFile>

namespace
{
// Groupe copié tel quel, sous-groupes compris ([Colors:Header][Inactive])
void copyGroup(const KConfigGroup &from, KConfigGroup to)
{
    const QMap<QString, QString> entries = from.entryMap();
    for (auto it = entries.cbegin(); it != entries.cend(); ++it)
        to.writeEntry(it.key(), it.value());
    const QStringList children = from.groupList();
    for (const QString &child : children)
        copyGroup(from.group(child), to.group(child));
}
}

bool NashiColorScheme::apply(const QString &schemeFile, const QString &name, KConfig &globals, bool *changed)
{
    if (changed)
        *changed = false;

    QFile file(schemeFile);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    // Même empreinte que Plasma : il réapplique le schéma si le fichier change
    const QString hash = QString::fromLatin1(QCryptographicHash::hash(file.readAll(), QCryptographicHash::Sha1).toHex());

    KConfigGroup general = globals.group(QStringLiteral("General"));
    if (general.readEntry("ColorScheme", QString()) == name && general.readEntry("ColorSchemeHash", QString()) == hash)
        return true;

    // Couleurs, barre de titre (WM), contraste (KDE), effets : tout sauf
    // [General], qui décrit le schéma lui-même
    const KConfig scheme(schemeFile, KConfig::SimpleConfig);
    const QStringList groups = scheme.groupList();
    for (const QString &groupName : groups) {
        if (groupName == QLatin1String("General"))
            continue;
        if (groupName.startsWith(QLatin1String("Colors:")) || groupName.startsWith(QLatin1String("ColorEffects:")))
            globals.deleteGroup(groupName);
        copyGroup(scheme.group(groupName), globals.group(groupName));
    }

    general.writeEntry("ColorScheme", name);
    general.writeEntry("ColorSchemeHash", hash);
    if (!globals.syncNow())
        return false;
    if (changed)
        *changed = true;
    return true;
}

void NashiColorScheme::notifyApplications()
{
    auto bus = QDBusConnection::sessionBus();

    auto blend = QDBusMessage::createMethodCall(QStringLiteral("org.kde.KWin"), QStringLiteral("/org/kde/KWin/BlendChanges"),
                                                QStringLiteral("org.kde.KWin.BlendChanges"), QStringLiteral("start"));
    blend << 300;
    bus.asyncCall(blend);

    // org.kde.KGlobalSettings.notifyChange(PaletteChanged = 0, 0), comme
    // notifyKcmChange de Plasma
    auto palette = QDBusMessage::createSignal(QStringLiteral("/KGlobalSettings"), QStringLiteral("org.kde.KGlobalSettings"),
                                              QStringLiteral("notifyChange"));
    palette << 0 << 0;
    bus.send(palette);
}
