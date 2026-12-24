#include "locksettings.h"

#include <KConfig>
#include <KConfigGroup>
#include <KSharedConfig>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QUrl>

using namespace Qt::StringLiterals;

namespace
{
const QString ImagePlugin = u"org.kde.image"_s;

KSharedConfig::Ptr config()
{
    KSharedConfig::Ptr config = KSharedConfig::openConfig(u"kscreenlockerrc"_s, KConfig::NoGlobals);
    config->reparseConfiguration();
    return config;
}

KConfigGroup imageGroup(const KSharedConfig::Ptr &config)
{
    return config->group(u"Greeter"_s).group(u"Wallpaper"_s).group(ImagePlugin).group(u"General"_s);
}
}

LockSettings::LockSettings(QObject *parent)
    : QObject(parent)
{
    load();
}

void LockSettings::load()
{
    const KSharedConfig::Ptr file = config();
    const KConfigGroup daemon = file->group(u"Daemon"_s);
    const KConfigGroup greeter = file->group(u"Greeter"_s);

    // Valeurs par défaut de kscreenlockersettings.kcfg
    const bool autolock = daemon.readEntry("Autolock", true);
    const int timeout = qRound(daemon.readEntry("Timeout", 5.0));
    const bool requirePassword = daemon.readEntry("RequirePassword", true);
    const QString plugin = greeter.readEntry("WallpaperPlugin", ImagePlugin);
    QString image = plugin == ImagePlugin ? imageGroup(file).readEntry("Image", QString()) : QString();
    if (image.startsWith(u"file://"_s))
        image = QUrl(image).toLocalFile();

    m_options = {
        { u"timeout"_s, autolock ? std::max(timeout, 1) : 0 },
        { u"lockOnResume"_s, daemon.readEntry("LockOnResume", true) },
        { u"grace"_s, requirePassword ? std::max(daemon.readEntry("LockGrace", 5), 0) : -1 },
        { u"wallpaper"_s, image },
        { u"otherWallpaper"_s, plugin != ImagePlugin },
    };
    emit optionsChanged();
}

void LockSettings::save()
{
    // KWin relit kscreenlockerrc à la demande, comme après kcm_screenlocker
    if (m_notifyKWin) {
        const auto message = QDBusMessage::createMethodCall(u"org.kde.screensaver"_s, u"/ScreenSaver"_s,
                                                            u"org.kde.screensaver"_s, u"configure"_s);
        QDBusConnection::sessionBus().asyncCall(message);
    }
    load();
}

void LockSettings::setTimeout(int minutes)
{
    const KSharedConfig::Ptr file = config();
    KConfigGroup daemon = file->group(u"Daemon"_s);
    daemon.writeEntry("Autolock", minutes > 0);
    // Délai gardé tel quel quand le verrouillage est coupé
    if (minutes > 0)
        daemon.writeEntry("Timeout", minutes);
    file->syncNow();
    save();
}

void LockSettings::setLockOnResume(bool lock)
{
    const KSharedConfig::Ptr file = config();
    file->group(u"Daemon"_s).writeEntry("LockOnResume", lock);
    file->syncNow();
    save();
}

void LockSettings::setGrace(int seconds)
{
    const KSharedConfig::Ptr file = config();
    KConfigGroup daemon = file->group(u"Daemon"_s);
    daemon.writeEntry("RequirePassword", seconds >= 0);
    if (seconds >= 0)
        daemon.writeEntry("LockGrace", seconds);
    file->syncNow();
    save();
}

void LockSettings::setWallpaper(const QString &image)
{
    QString path = image.trimmed();
    if (path.startsWith(u"file://"_s))
        path = QUrl(path).toLocalFile();

    const KSharedConfig::Ptr file = config();
    KConfigGroup greeter = file->group(u"Greeter"_s);
    KConfigGroup general = imageGroup(file);
    general.deleteEntry("PreviewImage");
    // Écran de verrouillage Nashi : lit son fond ici (config.xml du paquet)
    KConfigGroup nashi = greeter.group(u"LnF"_s).group(u"General"_s);
    if (path.isEmpty()) {
        nashi.deleteEntry("wallpaperImage");
        general.deleteEntry("Image");
        greeter.deleteEntry("WallpaperPlugin");
    } else {
        nashi.writeEntry("wallpaperImage", path);
        // L'écran de verrouillage tourne sous le même compte : il lit
        // l'image là où elle est
        greeter.writeEntry("WallpaperPlugin", ImagePlugin);
        general.writeEntry("Image", QUrl::fromLocalFile(path).toString());
    }
    file->syncNow();
    save();
}
