#include "systemactions.h"

#include "launchersearch.h"

#include <KApplicationTrader>
#include <KIO/ApplicationLauncherJob>
#include <KService>

#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QLocale>
#include <QProcess>
#include <QStandardPaths>
#include <QUrl>

using namespace Qt::StringLiterals;

namespace {

constexpr int Step = 10;

QString homeRelative(const QString &path)
{
    const QString home = QDir::homePath();
    return path.startsWith(home) ? u'~' + path.mid(home.size()) : path;
}

ActionResult failure(const QString &message)
{
    return { message, {}, false, true };
}

}

ActionResult SystemActions::run(const Intent &intent)
{
    const QString kind = intent.kind;
    const QString value = intent.value;

    if (kind == "volume"_L1 || kind == "volume.up"_L1 || kind == "volume.down"_L1) {
        const int level = qBound(0, kind == "volume"_L1 ? value.toInt()
            : m_audio.volume() + (kind == "volume.up"_L1 ? Step : -Step), 100);
        m_audio.setMuted(false);
        m_audio.setVolume(level);
        return { tr("Volume à %1 %.").arg(level) };
    }
    if (kind == "mute.on"_L1 || kind == "mute.off"_L1) {
        const bool mute = kind == "mute.on"_L1;
        m_audio.setMuted(mute);
        return { mute ? tr("Son coupé.") : tr("Son réactivé.") };
    }
    if (kind.startsWith("brightness"_L1)) {
        if (!m_display.brightnessAvailable())
            return failure(tr("Je ne peux pas régler la luminosité de cet écran."));
        const int level = qBound(5, kind == "brightness"_L1 ? value.toInt()
            : m_display.brightness() + (kind == "brightness.up"_L1 ? Step : -Step), 100);
        m_display.setBrightness(level);
        return { tr("Luminosité à %1 %.").arg(level) };
    }
    if (kind == "wifi.on"_L1 || kind == "wifi.off"_L1 || kind == "wifi"_L1) {
        if (!m_network.wifiAvailable())
            return failure(tr("Il n’y a pas de Wi-Fi sur cet ordinateur."));
        if (kind == "wifi"_L1)
            return { m_network.wifiEnabled() ? tr("Le Wi-Fi est activé.") : tr("Le Wi-Fi est désactivé.") };
        const bool on = kind == "wifi.on"_L1;
        m_network.setWifiEnabled(on);
        return { on ? tr("Wi-Fi activé.") : tr("Wi-Fi désactivé.") };
    }
    if (kind.startsWith("bluetooth."_L1)) {
        if (!m_bluetooth.bluetoothAvailable())
            return failure(tr("Il n’y a pas de Bluetooth disponible."));
        const bool on = kind == "bluetooth.on"_L1;
        m_bluetooth.setBluetoothEnabled(on);
        return { on ? tr("Bluetooth activé.") : tr("Bluetooth désactivé.") };
    }
    if (kind == "theme.dark"_L1) {
        m_theme.setDarkMode();
        return { tr("Mode sombre activé.") };
    }
    if (kind == "theme.light"_L1) {
        m_theme.setLightMode();
        return { tr("Mode clair activé.") };
    }
    if (kind == "accent"_L1) {
        m_theme.setPalette(value);
        return { tr("Couleur d’accent changée.") };
    }
    if (kind == "dnd.on"_L1 || kind == "dnd.off"_L1) {
        const bool on = kind == "dnd.on"_L1;
        m_theme.setDoNotDisturb(on);
        return { on ? tr("Je ne laisse plus rien te déranger.") : tr("Les notifications reviennent.") };
    }
    if (kind == "playpause"_L1 || kind.startsWith("media."_L1)) {
        if (m_media.player().value(u"name"_s).toString().isEmpty())
            return failure(tr("Aucun lecteur en cours."));
        if (kind == "playpause"_L1)
            m_media.playPause();
        else if (kind == "media.next"_L1)
            m_media.next();
        else
            m_media.previous();
        return { tr("C’est fait.") };
    }
    if (kind.startsWith("session."_L1)) {
        const bool possible = kind == "session.lock"_L1 ? m_power.canLock()
            : kind == "session.suspend"_L1 ? m_power.canSuspend()
            : kind == "session.reboot"_L1 ? m_power.canReboot() : m_power.canPowerOff();
        if (!possible)
            return failure(tr("Le système ne me permet pas de le faire."));
        if (kind == "session.lock"_L1) {
            m_power.lock();
            return { tr("Session verrouillée.") };
        }
        if (kind == "session.suspend"_L1) {
            m_power.suspend();
            return { tr("Mise en veille.") };
        }
        if (kind == "session.reboot"_L1)
            m_power.reboot();
        else
            m_power.powerOff();
        return { tr("À tout de suite !") };
    }
    if (kind == "newspace"_L1) {
        m_spaces.create(value);
        return { tr("Espace créé.") };
    }
    if (kind == "space.goto"_L1) {
        const QStringList names = m_spaces.names();
        const QString wanted = IntentEngine::fold(value);
        for (int i = 0; i < names.size(); ++i) {
            if (IntentEngine::fold(names.at(i)).startsWith(wanted)) {
                m_spaces.activate(i);
                return { tr("Direction « %1 ».").arg(names.at(i)) };
            }
        }
        return failure(tr("Je ne trouve pas d’espace « %1 ».").arg(value));
    }
    if (kind == "folder.open"_L1) {
        const auto location = value == "downloads"_L1 ? QStandardPaths::DownloadLocation
            : value == "documents"_L1 ? QStandardPaths::DocumentsLocation
            : value == "pictures"_L1 ? QStandardPaths::PicturesLocation
            : value == "music"_L1 ? QStandardPaths::MusicLocation
            : value == "videos"_L1 ? QStandardPaths::MoviesLocation
            : value == "desktop"_L1 ? QStandardPaths::DesktopLocation : QStandardPaths::HomeLocation;
        const QString path = QStandardPaths::writableLocation(location);
        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(path)))
            return failure(tr("Impossible d’ouvrir %1.").arg(homeRelative(path)));
        return { tr("J’ouvre %1.").arg(homeRelative(path)), {}, true };
    }
    if (kind == "app.open"_L1)
        return openApplication(value);
    if (kind == "app.id"_L1)
        return launch(value);
    if (kind == "app.close"_L1)
        return failure(tr("Je ne sais pas encore fermer les applications."));
    if (kind == "files.find"_L1)
        return findFiles(value);
    if (kind == "capture"_L1) {
        const QStringList arguments = value == "region"_L1 ? QStringList { u"-r"_s }
            : value == "window"_L1 ? QStringList { u"-u"_s } : QStringList { u"-b"_s, u"-f"_s };
        const QString shot = QStandardPaths::findExecutable(u"nashi-shot"_s);
        if (shot.isEmpty() || !QProcess::startDetached(shot, arguments))
            return failure(tr("Nashi Capture est introuvable."));
        return { tr("Capture lancée."), {}, true };
    }
    if (kind == "time"_L1) {
        const QDateTime now = QDateTime::currentDateTime();
        return { tr("Il est %1, nous sommes %2.").arg(QLocale().toString(now.time(), u"HH:mm"_s),
            QLocale().toString(now.date(), u"dddd d MMMM"_s)) };
    }
    return failure(tr("Pour ça, passe par la barre « Demande » : je ne sais pas encore le faire ici."));
}

ActionResult SystemActions::launch(const QString &desktopId)
{
    const KService::Ptr service = KService::serviceByDesktopName(desktopId);
    if (!service)
        return failure(tr("Je ne trouve plus cette application."));
    (new KIO::ApplicationLauncherJob(service))->start();
    return { tr("J’ouvre %1.").arg(service->name()), {}, true };
}

// Le nom exact, puis l'application Nashi, puis tout ce qui contient le
// mot, puis une faute de frappe près
ActionResult SystemActions::openApplication(const QString &name)
{
    const QString wanted = IntentEngine::fold(name);
    const KService::List services = KApplicationTrader::query([](const KService::Ptr &service) {
        return service && service->isApplication() && !service->noDisplay();
    });

    KService::List exact, nashi, containing, close;
    for (const KService::Ptr &service : services) {
        const QString label = IntentEngine::fold(service->name());
        const QString id = IntentEngine::fold(service->desktopEntryName());
        if (label == wanted || id == wanted)
            exact.append(service);
        if (id == "org.nashi."_L1 + wanted || label == "nashi "_L1 + wanted)
            nashi.append(service);
        if (wanted.size() >= 3 && (label.contains(wanted)
                || IntentEngine::fold(service->genericName()).contains(wanted)))
            containing.append(service);
        if (wanted.size() >= 4 && IntentEngine::oneTypoApart(label, wanted))
            close.append(service);
    }

    for (const KService::List &found : { exact, nashi, containing, close }) {
        if (found.isEmpty())
            continue;
        if (found.size() == 1)
            return launch(found.first()->desktopEntryName());
        ActionResult result { tr("Plusieurs applications correspondent. Laquelle ?") };
        for (const KService::Ptr &service : found.mid(0, 6))
            result.choices.append({ service->desktopEntryName(), service->name() });
        return result;
    }
    return failure(tr("Je ne trouve pas d’application « %1 ».").arg(name));
}

ActionResult SystemActions::findFiles(const QString &query)
{
    const QString recent = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
        + u"/recently-used.xbel"_s;
    const QStringList paths = LauncherSearch::findFiles(QDir::homePath(), recent, query, 8);
    if (paths.isEmpty())
        return failure(tr("Aucun fichier trouvé pour « %1 ».").arg(query));
    QStringList lines { tr("Voici ce que j’ai trouvé :") };
    for (const QString &path : paths)
        lines.append(homeRelative(path));
    return { lines.join(u'\n') };
}
