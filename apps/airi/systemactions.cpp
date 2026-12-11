#include "systemactions.h"

#include "launchersearch.h"

#include <KApplicationTrader>
#include <KIO/ApplicationLauncherJob>
#include <KService>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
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

// Le nom exact, puis l'application Nashi, puis tout ce qui contient le
// mot, puis une faute de frappe près : le premier groupe non vide
KService::List matching(const QString &name)
{
    const QString wanted = IntentEngine::fold(name);
    const KService::List services = KApplicationTrader::query([](const KService::Ptr &service) {
        // Airi est hors du menu, mais « ouvre Airi » montre son historique
        return service && service->isApplication()
            && (!service->noDisplay() || service->desktopEntryName() == "org.nashi.Airi"_L1);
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
        if (!found.isEmpty())
            return found;
    }
    return {};
}

// Les fenêtres sont connues du bureau seul : org.nashi.Desktop /Windows
QDBusReply<int> askDesktop(const QString &method, const QString &desktopId)
{
    auto message = QDBusMessage::createMethodCall(u"org.nashi.Desktop"_s, u"/Windows"_s,
        u"org.nashi.Windows"_s, method);
    message << desktopId;
    return QDBusConnection::sessionBus().call(message, QDBus::Block, 3000);
}

QDBusReply<int> askSurface(const QString &action, const QString &desktopId)
{
    auto message = QDBusMessage::createMethodCall(u"org.nashi.Desktop"_s, u"/Windows"_s,
        u"org.nashi.Windows"_s, u"Surface"_s);
    message << action << desktopId;
    return QDBusConnection::sessionBus().call(message, QDBus::Block, 3000);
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
        return closeApplication(value);
    if (kind == "app.close.id"_L1)
        return closeDesktopId(value);
    if (kind.startsWith("spatial."_L1))
        return surface(kind.mid(8), value);
    if (kind == "file.open"_L1)
        return openFile(value);
    if (kind == "file.path"_L1)
        return openPath(value);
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

ActionResult SystemActions::openApplication(const QString &name)
{
    const KService::List found = matching(name);
    if (found.isEmpty())
        return failure(tr("Je ne trouve pas d’application « %1 ».").arg(name));
    if (found.size() == 1)
        return launch(found.first()->desktopEntryName());
    ActionResult result { tr("Plusieurs applications correspondent. Laquelle ?") };
    for (const KService::Ptr &service : found.mid(0, 6))
        result.choices.append({ service->desktopEntryName(), service->name() });
    return result;
}

// Seules les applications ouvertes comptent. Fermer revient à cliquer
// sur la croix : l'application peut proposer d'enregistrer
ActionResult SystemActions::closeApplication(const QString &name)
{
    KService::List running;
    for (const KService::Ptr &service : matching(name)) {
        const QDBusReply<int> windows = askDesktop(u"Count"_s, service->desktopEntryName());
        if (!windows.isValid())
            return failure(tr("Le bureau Nashi ne répond pas : je ne vois pas les fenêtres."));
        if (windows.value() > 0)
            running.append(service);
    }
    if (running.isEmpty())
        return failure(tr("Je ne vois pas « %1 » parmi les applications ouvertes.").arg(name));
    if (running.size() == 1)
        return closeDesktopId(running.first()->desktopEntryName());
    ActionResult result { tr("Plusieurs applications correspondent. Laquelle ?") };
    result.choiceKind = u"app.close.id"_s;
    for (const KService::Ptr &service : running.mid(0, 6))
        result.choices.append({ service->desktopEntryName(), service->name() });
    return result;
}

ActionResult SystemActions::closeDesktopId(const QString &desktopId)
{
    const QDBusReply<int> closed = askDesktop(u"Close"_s, desktopId);
    if (!closed.isValid() || closed.value() == 0)
        return failure(tr("Je n’ai pas pu la fermer."));
    const KService::Ptr service = KService::serviceByDesktopName(desktopId);
    return { tr("Je ferme %1.").arg(service ? service->name() : desktopId) };
}

// « spatial.<action> » : <action> est suivi de « .id » après un choix
ActionResult SystemActions::surface(QString action, const QString &value)
{
    const bool chosen = action.endsWith(".id"_L1);
    if (chosen)
        action.chop(3);
    if (action == "hibernate"_L1)
        return failure(tr("Je ne sais pas encore mettre une application en hibernation."));

    QString desktopId = chosen ? value : QString();
    if (!chosen && !value.isEmpty()) {
        KService::List running;
        for (const KService::Ptr &service : matching(value)) {
            const QDBusReply<int> windows = askDesktop(u"Count"_s, service->desktopEntryName());
            if (!windows.isValid())
                return failure(tr("Le bureau Nashi ne répond pas : je ne vois pas les fenêtres."));
            if (windows.value() > 0)
                running.append(service);
        }
        if (running.isEmpty())
            return failure(tr("Je ne vois pas « %1 » parmi les applications ouvertes.").arg(value));
        if (running.size() > 1) {
            ActionResult result { tr("Plusieurs applications correspondent. Laquelle ?") };
            result.choiceKind = u"spatial."_s + action + u".id"_s;
            for (const KService::Ptr &service : running.mid(0, 6))
                result.choices.append({ service->desktopEntryName(), service->name() });
            return result;
        }
        desktopId = running.first()->desktopEntryName();
    }

    const QDBusReply<int> reply = askSurface(action, desktopId);
    if (!reply.isValid())
        return failure(tr("Le bureau Nashi ne répond pas : je ne vois pas les fenêtres."));
    switch (reply.value()) {
    case 1:
        return { tr("C’est fait.") };
    case 2:
        return failure(tr("Pour ça, active Nashi Spatial (Meta+Maj+E)."));
    case 3:
        return failure(tr("Je ne peux pas : disposition verrouillée, limite atteinte ou fenêtre non disposée."));
    default:
        return failure(tr("Je ne vois pas cette application parmi les applications ouvertes."));
    }
}

ActionResult SystemActions::openFile(const QString &name)
{
    const QString recent = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
        + u"/recently-used.xbel"_s;
    QStringList files, exact;
    for (const QString &path : LauncherSearch::findFiles(QDir::homePath(), recent, name, 20)) {
        const QFileInfo info(path);
        if (!info.isFile())
            continue;
        files.append(path);
        if (info.fileName().compare(name, Qt::CaseInsensitive) == 0)
            exact.append(path);
    }
    const QStringList found = exact.isEmpty() ? files : exact;
    if (found.isEmpty())
        return failure(tr("Aucun fichier trouvé pour « %1 ».").arg(name));
    if (found.size() == 1)
        return openPath(found.first());
    ActionResult result { tr("Plusieurs fichiers correspondent. Lequel ?") };
    result.choiceKind = u"file.path"_s;
    for (const QString &path : found.mid(0, 6))
        result.choices.append({ path, homeRelative(path) });
    return result;
}

// Un programme ne se lance pas depuis une phrase : on montre son dossier
ActionResult SystemActions::openPath(const QString &path)
{
    const QFileInfo info(path);
    static const QStringList programs { u"desktop"_s, u"sh"_s, u"appimage"_s, u"run"_s, u"exe"_s, u"jar"_s };
    const bool program = info.isExecutable() || programs.contains(info.suffix().toLower());
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(program ? info.absolutePath() : path)))
        return failure(tr("Impossible d’ouvrir %1.").arg(homeRelative(path)));
    if (program)
        return { tr("%1 est un programme : je t’ouvre seulement son dossier.").arg(info.fileName()), {}, true };
    return { tr("J’ouvre %1.").arg(homeRelative(path)), {}, true };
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
