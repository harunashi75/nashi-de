#include "systemcapabilities.h"

#include "controls/audiocontrol.h"
#include "controls/bluetoothcontrol.h"
#include "controls/displaycontrol.h"
#include "controls/mediacontrol.h"
#include "controls/networkcontrol.h"
#include "controls/powercontrol.h"
#include "controls/workspacecontrol.h"
#include "launchersearch.h"
#include "thememanager.h"

#include <KApplicationTrader>
#include <KIO/ApplicationLauncherJob>
#include <KService>

#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QLocale>
#include <QProcess>
#include <QStandardPaths>
#include <QUrl>

using namespace Qt::StringLiterals;

namespace Core {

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

}

SystemCapabilities::SystemCapabilities(const Controls &controls)
    : m_controls(controls)
{
}

void SystemCapabilities::registerIn(NashiCore &core)
{
    const auto add = [&core, this](const QString &id, const QString &title, const QStringList &kinds,
                                   ActionResult (SystemCapabilities::*run)(const Intent &)) {
        Capability capability;
        capability.id = id;
        capability.title = title;
        capability.kinds = kinds;
        capability.run = [this, run](const Intent &intent) { return (this->*run)(intent); };
        core.add(capability);
    };
    add(u"system.audio"_s, tr("Son"), { u"volume"_s, u"volume."_s, u"mute."_s }, &SystemCapabilities::audio);
    add(u"system.display"_s, tr("Luminosité"), { u"brightness"_s, u"brightness."_s }, &SystemCapabilities::display);
    add(u"system.network"_s, tr("Réseau"), { u"wifi"_s, u"wifi."_s }, &SystemCapabilities::network);
    add(u"system.bluetooth"_s, tr("Bluetooth"), { u"bluetooth."_s }, &SystemCapabilities::bluetooth);
    add(u"system.theme"_s, tr("Thème et notifications"),
        { u"theme."_s, u"accent"_s, u"dnd."_s }, &SystemCapabilities::theme);
    add(u"system.media"_s, tr("Lecture"), { u"playpause"_s, u"media."_s }, &SystemCapabilities::media);
    add(u"system.spaces"_s, tr("Espaces"), { u"newspace"_s, u"space.goto"_s }, &SystemCapabilities::spaces);
    add(u"system.files"_s, tr("Fichiers et dossiers"),
        { u"folder.open"_s, u"file.open"_s, u"file.path"_s, u"files.find"_s }, &SystemCapabilities::files);
    add(u"system.apps"_s, tr("Applications"), { u"app.open"_s, u"app.id"_s, u"app.close"_s, u"app.close.id"_s },
        &SystemCapabilities::apps);
    add(u"system.surface"_s, tr("Fenêtres (Nashi Spatial)"), { u"spatial."_s }, &SystemCapabilities::apps);
    add(u"system.capture"_s, tr("Capture"), { u"capture"_s }, &SystemCapabilities::capture);
    add(u"system.clock"_s, tr("Heure"), { u"time"_s }, &SystemCapabilities::clock);

    // Redémarrer ou éteindre ne part jamais sans accord ; toucher à la session
    // ou fermer une application sur une demande mal tapée non plus
    Capability session;
    session.id = u"system.session"_s;
    session.title = tr("Session");
    session.kinds = { u"session."_s };
    session.sensitive = { u"session.reboot"_s, u"session.poweroff"_s };
    session.sensitiveWhenCorrected = { u"session."_s };
    session.question = [](const Intent &intent) {
        return intent.kind == "session.reboot"_L1 ? tr("Redémarrer l’ordinateur ? (oui / non)")
            : intent.kind == "session.poweroff"_L1 ? tr("Éteindre l’ordinateur ? (oui / non)")
            : tr("Tu veux bien toucher à la session ? (oui / non)");
    };
    session.run = [this](const Intent &intent) { return this->session(intent); };
    core.add(session);

    if (const Capability *apps = core.find(u"app.close"_s)) {
        Capability closing = *apps;
        closing.sensitiveWhenCorrected = { u"app.close"_s };
        closing.question = [](const Intent &intent) {
            return intent.kind == "app.close"_L1 ? tr("Fermer « %1 » ? (oui / non)").arg(intent.value) : QString();
        };
        core.add(closing);
    }
}

ActionResult SystemCapabilities::audio(const Intent &intent)
{
    const QString kind = intent.kind;
    if (kind == "mute.on"_L1 || kind == "mute.off"_L1) {
        const bool mute = kind == "mute.on"_L1;
        m_controls.audio->setMuted(mute);
        return { mute ? tr("Son coupé.") : tr("Son réactivé.") };
    }
    const int level = qBound(0, kind == "volume"_L1 ? intent.value.toInt()
        : m_controls.audio->volume() + (kind == "volume.up"_L1 ? Step : -Step), 100);
    m_controls.audio->setMuted(false);
    m_controls.audio->setVolume(level);
    return { tr("Volume à %1 %.").arg(level) };
}

ActionResult SystemCapabilities::display(const Intent &intent)
{
    if (!m_controls.display->brightnessAvailable())
        return failure(tr("Je ne peux pas régler la luminosité de cet écran."));
    const QString kind = intent.kind;
    const int level = qBound(5, kind == "brightness"_L1 ? intent.value.toInt()
        : m_controls.display->brightness() + (kind == "brightness.up"_L1 ? Step : -Step), 100);
    m_controls.display->setBrightness(level);
    return { tr("Luminosité à %1 %.").arg(level) };
}

ActionResult SystemCapabilities::network(const Intent &intent)
{
    const QString kind = intent.kind;
    if (!m_controls.network->wifiAvailable())
        return failure(tr("Il n’y a pas de Wi-Fi sur cet ordinateur."));
    if (kind == "wifi"_L1)
        return { m_controls.network->wifiEnabled() ? tr("Le Wi-Fi est activé.") : tr("Le Wi-Fi est désactivé.") };
    const bool on = kind == "wifi.on"_L1;
    m_controls.network->setWifiEnabled(on);
    return { on ? tr("Wi-Fi activé.") : tr("Wi-Fi désactivé.") };
}

ActionResult SystemCapabilities::bluetooth(const Intent &intent)
{
    if (!m_controls.bluetooth->bluetoothAvailable())
        return failure(tr("Il n’y a pas de Bluetooth disponible."));
    const bool on = intent.kind == "bluetooth.on"_L1;
    m_controls.bluetooth->setBluetoothEnabled(on);
    return { on ? tr("Bluetooth activé.") : tr("Bluetooth désactivé.") };
}

ActionResult SystemCapabilities::theme(const Intent &intent)
{
    const QString kind = intent.kind;
    if (kind == "theme.dark"_L1) {
        m_controls.theme->setDarkMode();
        return { tr("Mode sombre activé.") };
    }
    if (kind == "theme.light"_L1) {
        m_controls.theme->setLightMode();
        return { tr("Mode clair activé.") };
    }
    if (kind == "accent"_L1) {
        m_controls.theme->setPalette(intent.value);
        return { tr("Couleur d’accent changée.") };
    }
    const bool on = kind == "dnd.on"_L1;
    m_controls.theme->setDoNotDisturb(on);
    return { on ? tr("Je ne laisse plus rien te déranger.") : tr("Les notifications reviennent.") };
}

ActionResult SystemCapabilities::media(const Intent &intent)
{
    const QString kind = intent.kind;
    if (m_controls.media->player().value(u"name"_s).toString().isEmpty())
        return failure(tr("Aucun lecteur en cours."));
    if (kind == "playpause"_L1)
        m_controls.media->playPause();
    else if (kind == "media.next"_L1)
        m_controls.media->next();
    else
        m_controls.media->previous();
    return { tr("C’est fait.") };
}

ActionResult SystemCapabilities::session(const Intent &intent)
{
    const QString kind = intent.kind;
    PowerControl &power = *m_controls.power;
    const bool possible = kind == "session.lock"_L1 ? power.canLock()
        : kind == "session.suspend"_L1 ? power.canSuspend()
        : kind == "session.reboot"_L1 ? power.canReboot() : power.canPowerOff();
    if (!possible)
        return failure(tr("Le système ne me permet pas de le faire."));
    if (kind == "session.lock"_L1) {
        power.lock();
        return { tr("Session verrouillée.") };
    }
    if (kind == "session.suspend"_L1) {
        power.suspend();
        return { tr("Mise en veille.") };
    }
    if (kind == "session.reboot"_L1)
        power.reboot();
    else
        power.powerOff();
    return { tr("À tout de suite !") };
}

ActionResult SystemCapabilities::spaces(const Intent &intent)
{
    if (intent.kind == "newspace"_L1) {
        m_controls.spaces->create(intent.value);
        return { tr("Espace créé.") };
    }
    const QStringList names = m_controls.spaces->names();
    const QString wanted = IntentEngine::fold(intent.value);
    for (int i = 0; i < names.size(); ++i) {
        if (IntentEngine::fold(names.at(i)).startsWith(wanted)) {
            m_controls.spaces->activate(i);
            return { tr("Direction « %1 ».").arg(names.at(i)) };
        }
    }
    return failure(tr("Je ne trouve pas d’espace « %1 ».").arg(intent.value));
}

ActionResult SystemCapabilities::files(const Intent &intent)
{
    const QString kind = intent.kind;
    const QString value = intent.value;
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
    if (kind == "file.open"_L1)
        return openFile(value);
    if (kind == "file.path"_L1)
        return openPath(value);
    return findFiles(value);
}

ActionResult SystemCapabilities::apps(const Intent &intent)
{
    const QString kind = intent.kind;
    if (kind == "app.open"_L1)
        return openApplication(intent.value);
    if (kind == "app.id"_L1)
        return launch(intent.value);
    if (kind == "app.close"_L1)
        return closeApplication(intent.value);
    if (kind == "app.close.id"_L1)
        return closeDesktopId(intent.value);
    return surface(kind.mid(8), intent.value);
}

ActionResult SystemCapabilities::capture(const Intent &intent)
{
    const QString value = intent.value;
    const QStringList arguments = value == "region"_L1 ? QStringList { u"-r"_s }
        : value == "window"_L1 ? QStringList { u"-u"_s } : QStringList { u"-b"_s, u"-f"_s };
    const QString shot = QStandardPaths::findExecutable(u"nashi-shot"_s);
    if (shot.isEmpty() || !QProcess::startDetached(shot, arguments))
        return failure(tr("Nashi Capture est introuvable."));
    return { tr("Capture lancée."), {}, true };
}

ActionResult SystemCapabilities::clock(const Intent &)
{
    const QDateTime now = QDateTime::currentDateTime();
    return { tr("Il est %1, nous sommes %2.").arg(QLocale().toString(now.time(), u"HH:mm"_s),
        QLocale().toString(now.date(), u"dddd d MMMM"_s)) };
}

ActionResult SystemCapabilities::launch(const QString &desktopId)
{
    const KService::Ptr service = KService::serviceByDesktopName(desktopId);
    if (!service)
        return failure(tr("Je ne trouve plus cette application."));
    (new KIO::ApplicationLauncherJob(service))->start();
    return { tr("J’ouvre %1.").arg(service->name()), {}, true };
}

ActionResult SystemCapabilities::openApplication(const QString &name)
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
ActionResult SystemCapabilities::closeApplication(const QString &name)
{
    KService::List running;
    for (const KService::Ptr &service : matching(name)) {
        if (m_controls.countWindows && m_controls.countWindows(service->desktopEntryName()) > 0)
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

ActionResult SystemCapabilities::closeDesktopId(const QString &desktopId)
{
    if (!m_controls.closeWindows || m_controls.closeWindows(desktopId) == 0)
        return failure(tr("Je n’ai pas pu la fermer."));
    const KService::Ptr service = KService::serviceByDesktopName(desktopId);
    return { tr("Je ferme %1.").arg(service ? service->name() : desktopId) };
}

// « spatial.<action> » : <action> est suivi de « .id » après un choix
ActionResult SystemCapabilities::surface(QString action, const QString &value)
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
            if (m_controls.countWindows && m_controls.countWindows(service->desktopEntryName()) > 0)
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

    if (!m_controls.surfaceAction)
        return failure(tr("Le bureau Nashi ne répond pas : je ne vois pas les fenêtres."));
    switch (m_controls.surfaceAction(action, desktopId)) {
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

ActionResult SystemCapabilities::openFile(const QString &name)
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
ActionResult SystemCapabilities::openPath(const QString &path)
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

ActionResult SystemCapabilities::findFiles(const QString &query)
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

}
