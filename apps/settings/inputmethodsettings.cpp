#include "inputmethodsettings.h"

#include <KConfigGroup>
#include <KDesktopFile>
#include <KSharedConfig>

#include <QDir>
#include <QSet>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace {

KConfigGroup waylandGroup()
{
    KSharedConfig::Ptr config = KSharedConfig::openConfig(u"kwinrc"_s);
    config->reparseConfiguration();
    return config->group(u"Wayland"_s);
}

} // namespace

InputMethodSettings::InputMethodSettings(QObject *parent)
    : QObject(parent)
{
    m_methods.append(QVariantMap { { u"id"_s, QString() }, { u"label"_s, u"Aucune"_s } });

    // Un fichier personnel masque celui du système du même nom
    QSet<QString> seen;
    const QStringList folders = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    for (const QString &folder : folders) {
        const QDir dir(folder);
        const QStringList names = dir.entryList({ u"*.desktop"_s }, QDir::Files, QDir::Name);
        for (const QString &name : names) {
            if (seen.contains(name))
                continue;
            seen.insert(name);
            const KDesktopFile file(dir.filePath(name));
            const KConfigGroup group = file.desktopGroup();
            if (group.readEntry("X-KDE-Wayland-VirtualKeyboard", false) && !group.readEntry("Hidden", false))
                m_methods.append(QVariantMap { { u"id"_s, dir.filePath(name) }, { u"label"_s, file.readName() } });
        }
    }

    m_current = waylandGroup().readPathEntry("InputMethod", QString());
}

void InputMethodSettings::setCurrent(const QString &path)
{
    if (path == m_current)
        return;
    KConfigGroup group = waylandGroup();
    // Notify : KWin surveille cette clé et change de méthode aussitôt
    group.writePathEntry("InputMethod", path, KConfig::Notify);
    group.syncNow();
    m_current = path;
    emit currentChanged();
}
