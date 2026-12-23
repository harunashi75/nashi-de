#include "systemcapabilities.h"

#include "appnames.h"

#include "controls/audiocontrol.h"
#include "controls/bluetoothcontrol.h"
#include "controls/displaycontrol.h"
#include "controls/mediacontrol.h"
#include "controls/networkcontrol.h"
#include "controls/powercontrol.h"
#include "controls/wifinetworks.h"
#include "launchersearch.h"
#include "pathresolve.h"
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
#include <QRegularExpression>
#include <QFile>
#include <csignal>
#include <unistd.h>
#include <QTimer>
#include <QStandardPaths>
#include <QUrl>

using namespace Qt::StringLiterals;

namespace Core {

namespace {

bool isShell(const QString &desktopId);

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

    KService::List exact, nashi, containing, close, elsewhere;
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

    for (const KService::List &found : { exact, nashi, containing }) {
        if (!found.isEmpty())
            return found;
    }
    // Pas dans la langue du menu : son nom d'origine et ses mots-clés, lus
    // dans le fichier .desktop (toutes les langues y sont)
    for (const KService::Ptr &service : services) {
        if (!service->entryPath().isEmpty() && AppNames::matches(service->entryPath(), wanted))
            elsewhere.append(service);
    }
    for (const KService::List &found : { elsewhere, close }) {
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
    using Run = ActionResult (SystemCapabilities::*)(const Intent &);
    using Answer = QVariantList (SystemCapabilities::*)(const Intent &) const;
    const auto add = [&core, this](const QString &id, const QString &title, const QStringList &kinds, Run run,
                                   Answer answer = nullptr) {
        Capability capability;
        capability.id = id;
        capability.title = title;
        capability.kinds = kinds;
        capability.run = [this, run](const Intent &intent) { return (this->*run)(intent); };
        if (answer)
            capability.answer = [this, answer](const Intent &intent) { return (this->*answer)(intent); };
        core.add(capability);
    };
    add(u"system.audio"_s, tr("Son"), { u"volume"_s, u"volume."_s, u"mute."_s, u"mic."_s }, &SystemCapabilities::audio,
        &SystemCapabilities::answerAudio);
    add(u"system.display"_s, tr("Luminosité"), { u"brightness"_s, u"brightness."_s }, &SystemCapabilities::display,
        &SystemCapabilities::answerDisplay);
    add(u"system.network"_s, tr("Réseau"), { u"wifi"_s, u"wifi."_s }, &SystemCapabilities::network,
        &SystemCapabilities::answerNetwork);
    add(u"system.bluetooth"_s, tr("Bluetooth"), { u"bluetooth."_s }, &SystemCapabilities::bluetooth);
    add(u"system.nightlight"_s, tr("Veilleuse"), { u"nightlight."_s }, &SystemCapabilities::nightLight);
    // Jumeler ou oublier un appareil : la barre le fait tout de suite, un
    // autre programme doit d'abord demander
    if (const Capability *found = core.find(u"bluetooth.pair"_s)) {
        Capability pairing = *found;
        pairing.sensitiveWhenCorrected = { u"bluetooth.pair"_s, u"bluetooth.answer"_s, u"bluetooth.connect"_s,
            u"bluetooth.disconnect"_s };
        core.add(pairing);
    }
    add(u"system.theme"_s, tr("Thème et notifications"),
        { u"theme."_s, u"accent"_s, u"dnd."_s, u"notifications."_s, u"airi."_s }, &SystemCapabilities::theme,
        &SystemCapabilities::answerTheme);
    add(u"system.media"_s, tr("Lecture"), { u"playpause"_s, u"media."_s, u"cinema"_s, u"subtitles"_s },
        &SystemCapabilities::media, &SystemCapabilities::answerMedia);
    add(u"system.files"_s, tr("Fichiers et dossiers"),
        { u"folder.open"_s, u"folder.path"_s, u"path.open"_s, u"file.open"_s, u"file.path"_s, u"files.find"_s, u"terminal.open"_s, u"terminal.path"_s }, &SystemCapabilities::files);
    add(u"system.apps"_s, tr("Applications"), { u"app.open"_s, u"app.id"_s, u"app.close"_s, u"app.close.id"_s },
        &SystemCapabilities::apps);
    add(u"system.spatial"_s, tr("Nashi Spatial"), { u"spatial.on"_s, u"spatial.off"_s, u"spatial.list"_s },
        &SystemCapabilities::spatial, &SystemCapabilities::answerSpatial);
    add(u"system.surface"_s, tr("Fenêtres (Nashi Spatial)"), { u"spatial."_s }, &SystemCapabilities::apps);
    add(u"system.capture"_s, tr("Capture"), { u"capture"_s }, &SystemCapabilities::capture,
        &SystemCapabilities::answerCapture);
    add(u"system.clock"_s, tr("Heure"), { u"time"_s }, &SystemCapabilities::clock, &SystemCapabilities::answerClock);
    add(u"system.sound"_s, tr("Sortie audio"), { u"sound."_s }, &SystemCapabilities::audio);
    registerPanels(core);

    // « wifi » : chercher les réseaux avant de répondre
    if (const Capability *network = core.find(u"wifi"_s)) {
        Capability scanning = *network;
        scanning.prepare = [this](const Intent &intent) {
            if (intent.kind == "wifi"_L1 && m_controls.wifi)
                m_controls.wifi->scan();
        };
        core.add(scanning);
        if (m_controls.wifi)
            core.watch(m_controls.wifi, &WifiNetworks::networksChanged);
        if (m_controls.network)
            core.watch(m_controls.network, &NetworkControl::wifiEnabledChanged);
    }
    if (m_controls.media)
        core.watch(m_controls.media, &MediaControl::playerChanged);

    // Redémarrer ou éteindre ne part jamais sans accord ; toucher à la session
    // ou fermer une application sur une demande mal tapée non plus
    Capability session;
    session.id = u"system.session"_s;
    session.title = tr("Session");
    // Une par une : une action inconnue n'est à personne, et surtout pas à
    // l'extinction
    session.kinds = { u"session.lock"_s, u"session.suspend"_s, u"session.reboot"_s, u"session.poweroff"_s };
    session.sensitive = { u"session.reboot"_s, u"session.poweroff"_s };
    session.sensitiveWhenCorrected = { u"session."_s };
    session.question = [](const Intent &intent) {
        return intent.kind == "session.reboot"_L1 ? tr("Redémarrer l’ordinateur ? (oui / non)")
            : intent.kind == "session.poweroff"_L1 ? tr("Éteindre l’ordinateur ? (oui / non)")
            : tr("Tu veux bien toucher à la session ? (oui / non)");
    };
    session.run = [this](const Intent &intent) { return this->session(intent); };
    core.add(session);

    // Fermer tout, ou arrêter les processus d'une application, ne part jamais
    // sans un oui
    Capability bulk;
    bulk.id = u"system.bulk"_s;
    bulk.title = tr("Fermer plusieurs applications");
    bulk.kinds = { u"app.closeall"_s, u"app.quit"_s };
    bulk.sensitive = { u"app.closeall"_s, u"app.quit"_s };
    bulk.question = [this](const Intent &intent) {
        if (intent.kind == "app.quit"_L1)
            return tr("Arrêter tous les processus de « %1 » ? (oui / non)").arg(intent.value);
        QStringList names;
        for (const RunningApp &app : appsToClose(intent.value))
            names.append(app.name);
        return names.isEmpty() ? QString() : tr("Fermer %1 ? (oui / non)").arg(names.join(u", "_s));
    };
    bulk.run = [this](const Intent &intent) {
        return intent.kind == "app.quit"_L1 ? quitProcesses(intent) : closeAll(intent);
    };
    core.add(bulk);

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
    if (kind == "sound.output"_L1) {
        m_controls.audio->setOutput(intent.value);
        return { tr("Sortie audio changée.") };
    }
    if (kind == "mic.on"_L1 || kind == "mic.off"_L1) {
        if (m_controls.audio->microphone() < 0)
            return failure(tr("Je ne trouve pas de micro."));
        const bool open = kind == "mic.on"_L1;
        const bool was = m_controls.audio->microphone() == 1;
        m_controls.audio->setMicrophoneMuted(!open);
        ActionResult result { open ? tr("Micro ouvert.") : tr("Micro coupé.") };
        if (was != open)
            result.undoKind = open ? u"mic.off"_s : u"mic.on"_s;
        return result;
    }
    if (kind == "mute.on"_L1 || kind == "mute.off"_L1) {
        const bool mute = kind == "mute.on"_L1;
        const bool was = m_controls.audio->muted();
        m_controls.audio->setMuted(mute);
        ActionResult result { mute ? tr("Son coupé.") : tr("Son réactivé.") };
        if (was != mute)
            result.undoKind = mute ? u"mute.off"_s : u"mute.on"_s;
        return result;
    }
    const int before = m_controls.audio->volume();
    const int level = qBound(0, kind == "volume"_L1 ? intent.value.toInt()
        : m_controls.audio->volume() + (kind == "volume.up"_L1 ? Step : -Step), 100);
    m_controls.audio->setMuted(false);
    m_controls.audio->setVolume(level);
    ActionResult result { tr("Volume à %1 %.").arg(level) };
    result.undoKind = u"volume"_s;
    result.undoValue = QString::number(before);
    return result;
}

ActionResult SystemCapabilities::nightLight(const Intent &intent)
{
    if (!m_controls.nightLight || m_controls.nightLight() < 0 || !m_controls.setNightLight)
        return failure(tr("La veilleuse n’est pas disponible ici."));
    const bool on = intent.kind == "nightlight.on"_L1;
    const bool was = m_controls.nightLight() == 1;
    m_controls.setNightLight(on);
    ActionResult result { on ? tr("Veilleuse allumée.") : tr("Veilleuse éteinte.") };
    if (was != on)
        result.undoKind = on ? u"nightlight.off"_s : u"nightlight.on"_s;
    return result;
}

ActionResult SystemCapabilities::display(const Intent &intent)
{
    if (!m_controls.display->brightnessAvailable())
        return failure(tr("Je ne peux pas régler la luminosité de cet écran."));
    const QString kind = intent.kind;
    const int before = m_controls.display->brightness();
    const int level = qBound(5, kind == "brightness"_L1 ? intent.value.toInt()
        : m_controls.display->brightness() + (kind == "brightness.up"_L1 ? Step : -Step), 100);
    m_controls.display->setBrightness(level);
    ActionResult result { tr("Luminosité à %1 %.").arg(level) };
    result.undoKind = u"brightness"_s;
    result.undoValue = QString::number(before);
    return result;
}

ActionResult SystemCapabilities::network(const Intent &intent)
{
    const QString kind = intent.kind;
    if (!m_controls.network->wifiAvailable())
        return failure(tr("Il n’y a pas de Wi-Fi sur cet ordinateur."));
    if (kind == "wifi"_L1)
        return { m_controls.network->wifiEnabled() ? tr("Le Wi-Fi est activé.") : tr("Le Wi-Fi est désactivé.") };
    if (kind == "wifi.connect"_L1) {
        if (!m_controls.wifi)
            return failure(tr("Je ne peux pas me connecter à un réseau ici."));
        m_controls.wifi->connectTo(intent.value);
        return { tr("Connexion à « %1 ».").arg(intent.value) };
    }
    const bool on = kind == "wifi.on"_L1;
    const bool was = m_controls.network->wifiEnabled();
    m_controls.network->setWifiEnabled(on);
    ActionResult result { on ? tr("Wi-Fi activé.") : tr("Wi-Fi désactivé.") };
    if (was != on)
        result.undoKind = on ? u"wifi.off"_s : u"wifi.on"_s;
    return result;
}

ActionResult SystemCapabilities::bluetooth(const Intent &intent)
{
    if (!m_controls.bluetooth->bluetoothAvailable())
        return failure(tr("Il n’y a pas de Bluetooth disponible."));
    const QString kind = intent.kind;
    m_bluetoothError.clear();
    if (kind == "bluetooth.connect"_L1) {
        m_controls.bluetooth->connectBluetoothDevice(intent.value);
        return { tr("Je connecte l’appareil.") };
    }
    if (kind == "bluetooth.disconnect"_L1) {
        m_controls.bluetooth->disconnectBluetoothDevice(intent.value);
        return { tr("Je déconnecte l’appareil.") };
    }
    if (kind == "bluetooth.pair"_L1) {
        m_controls.bluetooth->pairDevice(intent.value);
        return { tr("Je lance le jumelage.") };
    }
    if (kind == "bluetooth.answer"_L1) {
        m_controls.bluetooth->answerPairing(intent.value);
        return { tr("Code confirmé.") };
    }
    if (kind == "bluetooth.cancel"_L1) {
        m_controls.bluetooth->cancelPairing();
        return { tr("Jumelage annulé.") };
    }
    if (kind == "bluetooth.scan"_L1) {
        m_controls.bluetooth->startDiscovery();
        QTimer::singleShot(30 * 1000, m_controls.bluetooth, &BluetoothControl::stopDiscovery);
        return { tr("Je cherche les appareils.") };
    }
    if (kind != "bluetooth.on"_L1 && kind != "bluetooth.off"_L1)
        return failure(tr("Je ne sais pas faire ça avec le Bluetooth."));
    const bool on = intent.kind == "bluetooth.on"_L1;
    const bool was = m_controls.bluetooth->bluetoothEnabled();
    m_controls.bluetooth->setBluetoothEnabled(on);
    ActionResult result { on ? tr("Bluetooth activé.") : tr("Bluetooth désactivé.") };
    if (was != on)
        result.undoKind = on ? u"bluetooth.off"_s : u"bluetooth.on"_s;
    return result;
}

ActionResult SystemCapabilities::theme(const Intent &intent)
{
    const QString kind = intent.kind;
    if (kind == "theme.auto"_L1) {
        const QString before = m_controls.theme->mode();
        m_controls.theme->setAutoMode();
        ActionResult result { tr("Le thème suit l’heure.") };
        if (before == "dark"_L1 || before == "light"_L1)
            result.undoKind = before == "dark"_L1 ? u"theme.dark"_s : u"theme.light"_s;
        return result;
    }
    if (kind == "notifications.banners.on"_L1 || kind == "notifications.banners.off"_L1) {
        const bool shown = kind.endsWith(".on"_L1);
        m_controls.theme->setNotificationBanners(shown);
        return { shown ? tr("Les notifications s’annoncent.") : tr("Les notifications restent dans le centre.") };
    }
    if (kind == "airi.notifications.on"_L1 || kind == "airi.notifications.off"_L1) {
        const bool spoken = kind.endsWith(".on"_L1);
        m_controls.theme->setAiriNotifications(spoken);
        return { spoken ? tr("Je te dirai les notifications.") : tr("Je laisse les notifications en haut de l’écran.") };
    }
    if (kind.startsWith("theme."_L1) && kind != "theme.dark"_L1 && kind != "theme.light"_L1)
        return failure(tr("Je ne connais pas ce thème."));
    if (kind.startsWith("notifications."_L1) || kind.startsWith("airi."_L1))
        return failure(tr("Je ne sais pas régler ça."));
    if (kind == "theme.dark"_L1 || kind == "theme.light"_L1) {
        const QString before = m_controls.theme->mode();
        const bool dark = kind == "theme.dark"_L1;
        if (dark)
            m_controls.theme->setDarkMode();
        else
            m_controls.theme->setLightMode();
        ActionResult result { dark ? tr("Mode sombre activé.") : tr("Mode clair activé.") };
        // Le mode automatique ne se rétablit pas par une demande
        if (before == "dark"_L1 || before == "light"_L1)
            result.undoKind = before == "dark"_L1 ? u"theme.dark"_s : u"theme.light"_s;
        return result;
    }
    if (kind == "accent"_L1) {
        const QString before = m_controls.theme->palette();
        m_controls.theme->setPalette(intent.value);
        ActionResult result { tr("Couleur d’accent changée.") };
        result.undoKind = u"accent"_s;
        result.undoValue = before;
        return result;
    }
    const bool on = kind == "dnd.on"_L1;
    const bool was = m_controls.theme->doNotDisturb();
    m_controls.theme->setDoNotDisturb(on);
    ActionResult result { on ? tr("Je ne laisse plus rien te déranger.") : tr("Les notifications reviennent.") };
    if (was != on)
        result.undoKind = on ? u"dnd.off"_s : u"dnd.on"_s;
    return result;
}

ActionResult SystemCapabilities::media(const Intent &intent)
{
    const QString kind = intent.kind;
    const QString player = m_controls.media->player().value(u"name"_s).toString();
    if (kind == "cinema"_L1 || kind == "subtitles"_L1) {
        if (player != "nashi_media"_L1)
            return failure(tr("Aucun film ouvert dans le Lecteur."));
        if (kind == "cinema"_L1)
            m_controls.media->toggleCinema();
        else
            m_controls.media->cycleSubtitles();
        return { tr("C’est fait.") };
    }
    if (player.isEmpty())
        return failure(tr("Aucun lecteur en cours."));
    ActionResult result { tr("C’est fait.") };
    if (kind == "playpause"_L1) {
        m_controls.media->playPause();
        result.undoKind = u"playpause"_s;
    } else if (kind == "media.pause"_L1) {
        m_controls.media->pause();
        result.undoKind = u"media.play"_s;
    } else if (kind == "media.play"_L1) {
        m_controls.media->play();
        result.undoKind = u"media.pause"_s;
    } else if (kind == "media.next"_L1) {
        m_controls.media->next();
        result.undoKind = u"media.previous"_s;
    } else {
        m_controls.media->previous();
        result.undoKind = u"media.next"_s;
    }
    return result;
}

ActionResult SystemCapabilities::session(const Intent &intent)
{
    const QString kind = intent.kind;
    PowerControl *control = m_controls.power;
    const bool possible = control
        && (kind == "session.lock"_L1 ? control->canLock()
            : kind == "session.suspend"_L1 ? control->canSuspend()
            : kind == "session.reboot"_L1 ? control->canReboot()
            : kind == "session.poweroff"_L1 && control->canPowerOff());
    if (!possible)
        return failure(tr("Le système ne me permet pas de le faire."));
    PowerControl &power = *control;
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

ActionResult SystemCapabilities::files(const Intent &intent)
{
    const QString kind = intent.kind;
    const QString value = intent.value;
    if (kind == "folder.open"_L1)
        return openFolder(value);
    if (kind == "folder.path"_L1)
        return showFolder(value);
    if (kind == "path.open"_L1)
        return openLocation(value);
    if (kind == "terminal.open"_L1)
        return openTerminal(value);
    if (kind == "terminal.path"_L1)
        return startTerminal(value);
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
    // Calme : sans fenêtre ; l'image est copiée et gardée dans Images
    const QStringList common { u"-b"_s, u"-c"_s, u"-k"_s };
    const QStringList arguments = common + (value == "region"_L1 ? QStringList { u"-r"_s }
        : value == "window"_L1 ? QStringList { u"-u"_s } : QStringList { u"-f"_s });
    const QString shot = QStandardPaths::findExecutable(u"nashi-shot"_s);
    if (shot.isEmpty())
        return failure(tr("Nashi Capture est introuvable."));
    // Laisse la barre se refermer : elle ne doit pas être dans l'image
    QTimer::singleShot(450, [shot, arguments] { QProcess::startDetached(shot, arguments); });
    return { value == "region"_L1 ? tr("Glisse sur une zone.") : value == "window"_L1 ? tr("Clique sur une fenêtre.")
                                   : tr("Je capture l’écran."), {}, true };
}

namespace {

// Une ligne de réponse de la barre « Demande »
QVariantMap row(const QString &glyph, const QString &title, const QString &subtitle,
                const QString &kind = {}, const QString &value = {}, const QString &ui = {})
{
    return { { u"glyph"_s, glyph }, { u"title"_s, title }, { u"subtitle"_s, subtitle },
             { u"kind"_s, kind }, { u"value"_s, value }, { u"ui"_s, ui } };
}

}

QVariantList SystemCapabilities::answerAudio(const Intent &intent) const
{
    if (intent.kind != "volume"_L1)
        return {};
    return { row(u"action-run"_s, tr("Mettre le volume à %1 %").arg(intent.value), QString(), intent.kind, intent.value) };
}

QVariantList SystemCapabilities::answerDisplay(const Intent &intent) const
{
    if (intent.kind != "brightness"_L1)
        return {};
    return { row(u"action-run"_s, tr("Mettre la luminosité à %1 %").arg(intent.value), QString(), intent.kind, intent.value) };
}

QVariantList SystemCapabilities::answerTheme(const Intent &intent) const
{
    if (intent.kind != "accent"_L1)
        return {};
    const QHash<QString, QString> names {
        { u"lilac"_s, tr("Lilas") }, { u"mint"_s, tr("Menthe") }, { u"rose"_s, tr("Rose") },
        { u"sky"_s, tr("Ciel") }, { u"sun"_s, tr("Soleil") },
    };
    return { row(u"action-run"_s, tr("Changer l’accent : %1").arg(names.value(intent.value, intent.value)),
                 QString(), intent.kind, intent.value) };
}

QVariantList SystemCapabilities::answerClock(const Intent &) const
{
    const QDateTime now = QDateTime::currentDateTime();
    return { row(u"app-calendar"_s, tr("Il est %1").arg(QLocale().toString(now.time(), u"HH:mm"_s)),
                 QLocale().toString(now.date(), tr("dddd d MMMM"))) };
}

QVariantList SystemCapabilities::answerNetwork(const Intent &intent) const
{
    if (intent.kind != "wifi"_L1)
        return {};
    // Les réseaux se choisissent dans le contrôle éphémère
    return m_core ? m_core->answers(u"control"_s, u"wifi"_s) : QVariantList {};
}

QVariantList SystemCapabilities::answerMedia(const Intent &intent) const
{
    const QVariantMap player = m_controls.media->player();
    const QString name = player.value(u"name"_s).toString();
    const QString title = player.value(u"title"_s).toString();
    if (intent.kind == "playpause"_L1) {
        if (name.isEmpty())
            return { row(u"app-media"_s, tr("Aucun lecteur en cours"), tr("Lecture")) };
        return { row(u"app-media"_s, player.value(u"playing"_s).toBool() ? tr("Mettre en pause") : tr("Reprendre la lecture"),
                     title.isEmpty() ? name : title, intent.kind) };
    }
    if (intent.kind != "cinema"_L1 && intent.kind != "subtitles"_L1)
        return {};
    if (name != "nashi_media"_L1)
        return { row(u"app-media"_s, tr("Aucun film ouvert dans le Lecteur"), tr("Vidéo")) };
    return { row(u"app-media"_s, intent.kind == "cinema"_L1 ? tr("Regarder en plein écran") : tr("Changer les sous-titres"),
                 title.isEmpty() ? tr("Vidéo") : title, intent.kind) };
}

QVariantList SystemCapabilities::answerCapture(const Intent &intent) const
{
    QList<std::pair<QString, QString>> choices {
        { u"screen"_s, tr("Capturer l’écran maintenant") },
        { u"region"_s, tr("Capturer une zone") },
        { u"window"_s, tr("Capturer une fenêtre") },
    };
    // Le mode demandé d'abord
    std::stable_sort(choices.begin(), choices.end(), [&intent](const auto &a, const auto &b) {
        return (a.first == intent.value) > (b.first == intent.value);
    });
    QVariantList rows;
    for (const auto &[mode, title] : std::as_const(choices))
        rows.append(row(u"app-shot"_s, title, tr("Capture"), u"capture"_s, mode));
    return rows;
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
// Les fenêtres dont le titre contient ce nom (un site n'a pas d'application) :
// leur identifiant, « window:<id> » pour une fenêtre du navigateur
QList<QPair<QString, QString>> SystemCapabilities::windowsByTitle(const QString &name) const
{
    QList<QPair<QString, QString>> found;
    const QString wanted = IntentEngine::fold(name);
    if (!m_controls.windows || wanted.size() < 2)
        return found;
    for (const QVariant &entry : m_controls.windows()) {
        const QVariantMap window = entry.toMap();
        const QString id = window.value(u"desktopFileName"_s).toString();
        const QString title = window.value(u"title"_s).toString();
        if (isShell(id) || !IntentEngine::fold(title).contains(wanted))
            continue;
        const bool page = id.compare(u"firefox"_s, Qt::CaseInsensitive) == 0;
        const QString target = page ? u"window:"_s + window.value(u"internalId"_s).toString() : id;
        found.append({ target, title });
    }
    return found;
}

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
    // Une surface endormie, choisie dans la liste ou par « annule »
    if (chosen && action == "restore"_L1 && value.startsWith("asleep:"_L1))
        return wakeSurface(value.mid(7));
    // « ramène X » : X dort et n'a pas de fenêtre de côté à ramener
    if (!chosen && action == "restore"_L1 && !value.isEmpty()) {
        const QVariantList asleep = asleepMatching(value);
        bool aside = false;
        for (const KService::Ptr &service : matching(value)) {
            for (const QVariant &entry : m_controls.windows ? m_controls.windows() : QVariantList()) {
                const QVariantMap window = entry.toMap();
                aside = aside || (window.value(u"minimized"_s).toBool()
                                  && window.value(u"desktopFileName"_s).toString() == service->desktopEntryName());
            }
        }
        if (asleep.size() == 1 && !aside)
            return wakeSurface(asleep.first().toMap().value(u"key"_s).toString());
        if (asleep.size() > 1 && !aside) {
            ActionResult result { tr("Plusieurs surfaces en hibernation correspondent. Laquelle ?") };
            result.choiceKind = u"spatial.restore.id"_s;
            for (const QVariant &entry : asleep.mid(0, 6)) {
                const QVariantMap surface = entry.toMap();
                result.choices.append({ u"asleep:"_s + surface.value(u"key"_s).toString(),
                                        surface.value(u"title"_s).toString() });
            }
            return result;
        }
    }

    QString desktopId = chosen ? value : QString();
    if (!chosen && !value.isEmpty()) {
        KService::List running;
        for (const KService::Ptr &service : matching(value)) {
            if (m_controls.countWindows && m_controls.countWindows(service->desktopEntryName()) > 0)
                running.append(service);
        }
        // Une page Web ou une fenêtre sans application : par son titre
        if (running.isEmpty()) {
            const auto byTitle = windowsByTitle(value);
            if (byTitle.size() == 1) {
                desktopId = byTitle.first().first;
            } else if (byTitle.size() > 1) {
                ActionResult result { tr("Plusieurs applications correspondent. Laquelle ?") };
                result.choiceKind = u"spatial."_s + action + u".id"_s;
                for (const auto &[id, title] : byTitle.mid(0, 6))
                    result.choices.append({ id, title });
                return result;
            }
        }
        if (running.isEmpty() && desktopId.isEmpty())
            return failure(tr("Je ne vois pas « %1 » parmi les applications ouvertes.").arg(value));
        if (running.size() > 1) {
            ActionResult result { tr("Plusieurs applications correspondent. Laquelle ?") };
            result.choiceKind = u"spatial."_s + action + u".id"_s;
            for (const KService::Ptr &service : running.mid(0, 6))
                result.choices.append({ service->desktopEntryName(), service->name() });
            return result;
        }
        if (!running.isEmpty())
            desktopId = running.first()->desktopEntryName();
    }

    if (action == "hibernate"_L1)
        return hibernateSurface(desktopId);
    if (!m_controls.surfaceAction)
        return failure(tr("Le bureau Nashi ne répond pas : je ne vois pas les fenêtres."));
    switch (m_controls.surfaceAction(action, desktopId)) {
    case 1: {
        ActionResult result { tr("C’est fait.") };
        // Ce qui remet les choses comme avant, quand ça existe
        static const QHash<QString, QString> opposite {
            { u"dormant"_s, u"restore"_s }, { u"restore"_s, u"dormant"_s },
            { u"larger"_s, u"smaller"_s }, { u"smaller"_s, u"larger"_s },
            { u"lock"_s, u"unlock"_s }, { u"unlock"_s, u"lock"_s },
            { u"focus"_s, u"coexist"_s },
        };
        const bool global = action == "coexist"_L1 || action == "lock"_L1 || action == "unlock"_L1;
        const bool undoable = opposite.contains(action)
            && (action != "focus"_L1 || (m_controls.spatialEnabled && m_controls.spatialEnabled()));
        if (undoable) {
            const QString back = opposite.value(action);
            const bool backGlobal = back == "coexist"_L1 || back == "lock"_L1 || back == "unlock"_L1;
            result.undoKind = u"spatial."_s + back + (backGlobal ? QString() : u".id"_s);
            result.undoValue = backGlobal || global ? QString() : desktopId;
        }
        return result;
    }
    case 2:
        return failure(tr("Pour ça, active Nashi Spatial (Meta+Maj+E)."));
    case 3:
        return failure(tr("Je ne peux pas : disposition verrouillée, limite atteinte ou fenêtre non disposée."));
    default:
        return failure(tr("Je ne vois pas cette application parmi les applications ouvertes."));
    }
}

ActionResult SystemCapabilities::hibernateSurface(const QString &target)
{
    if (!m_controls.hibernate)
        return failure(tr("Je ne sais pas mettre une application en hibernation ici."));
    // Son nom : celui de l'application, ou le titre d'une page
    QString name;
    if (target.startsWith("window:"_L1)) {
        for (const QVariant &entry : m_controls.windows ? m_controls.windows() : QVariantList()) {
            if (entry.toMap().value(u"internalId"_s).toString() == target.mid(7))
                name = entry.toMap().value(u"title"_s).toString();
        }
    } else if (const KService::Ptr service = KService::serviceByDesktopName(target)) {
        name = service->name();
    }
    if (name.isEmpty())
        name = target;
    QString key;
    switch (m_controls.hibernate(target, &key)) {
    case Falling: {
        ActionResult result { tr("%1 se met en hibernation. Dis « ramène %1 » quand tu en as besoin : tout reviendra comme avant.").arg(name) };
        result.undoKind = u"spatial.restore.id"_s;
        result.undoValue = u"asleep:"_s + key;
        return result;
    }
    case Incompatible:
        return failure(tr("%1 ne sait pas revenir là où tu en étais. Dis plutôt « mets %1 de côté ».").arg(name));
    case Busy:
        return failure(tr("Un programme tourne encore dans %1 : je le laisse ouvert.").arg(name));
    default:
        return failure(tr("Je ne vois pas cette application parmi les applications ouvertes."));
    }
}

ActionResult SystemCapabilities::wakeSurface(const QString &key)
{
    QString title;
    for (const QVariant &entry : m_controls.asleep ? m_controls.asleep() : QVariantList()) {
        if (entry.toMap().value(u"key"_s).toString() == key)
            title = entry.toMap().value(u"title"_s).toString();
    }
    if (title.isEmpty() || !m_controls.wake || !m_controls.wake(key))
        return failure(tr("Cette surface n’est plus en hibernation."));
    ActionResult result { tr("Je ramène « %1 ».").arg(title) };
    result.opened = true;
    return result;
}

QVariantList SystemCapabilities::asleepMatching(const QString &name) const
{
    QVariantList found;
    const QString wanted = IntentEngine::fold(name.simplified());
    if (!m_controls.asleep || wanted.size() < 2)
        return found;
    QStringList apps;
    for (const KService::Ptr &service : matching(name))
        apps.append(service->desktopEntryName());
    for (const QVariant &entry : m_controls.asleep()) {
        const QVariantMap surface = entry.toMap();
        const QString app = surface.value(u"app"_s).toString();
        if (apps.contains(app, Qt::CaseInsensitive)
            || IntentEngine::fold(surface.value(u"title"_s).toString()).contains(wanted))
            found.append(surface);
    }
    return found;
}

ActionResult SystemCapabilities::spatial(const Intent &intent)
{
    if (!m_controls.spatialEnabled || !m_controls.setSpatialEnabled)
        return failure(tr("Je ne peux pas régler Nashi Spatial ici."));
    if (intent.kind == "spatial.list"_L1) {
        QStringList lines;
        for (const QVariant &row : answerSpatial(intent)) {
            const QVariantMap map = row.toMap();
            const QString detail = map.value(u"subtitle"_s).toString();
            lines.append(detail.isEmpty() ? map.value(u"title"_s).toString()
                                          : map.value(u"title"_s).toString() + u" : "_s + detail);
        }
        return { lines.join(u'\n') };
    }
    const bool on = intent.kind == "spatial.on"_L1;
    if (m_controls.spatialEnabled() == on)
        return { on ? tr("Nashi Spatial est déjà activé.") : tr("Nashi Spatial est déjà désactivé.") };
    m_controls.setSpatialEnabled(on);
    ActionResult result { on ? tr("Nashi Spatial est activé.") : tr("Nashi Spatial est désactivé.") };
    result.undoKind = on ? u"spatial.off"_s : u"spatial.on"_s;
    return result;
}

QVariantList SystemCapabilities::answerSpatial(const Intent &intent) const
{
    if (intent.kind != "spatial.list"_L1)
        return {};
    if (!m_controls.spatialEnabled || !m_controls.windows)
        return {};
    // Les surfaces en hibernation, à la fin ; un clic les réveille
    QVariantList asleep;
    for (const QVariant &entry : m_controls.asleep ? m_controls.asleep() : QVariantList()) {
        const QVariantMap surface = entry.toMap();
        asleep.append(row(u"action-run"_s, surface.value(u"title"_s).toString(), tr("En hibernation"),
                          u"spatial.restore.id"_s, u"asleep:"_s + surface.value(u"key"_s).toString()));
    }
    if (!m_controls.spatialEnabled())
        return QVariantList { row(u"action-run"_s, tr("Nashi Spatial est désactivé"), tr("Activer Spatial"), u"spatial.on"_s) }
            + asleep;
    // Au premier plan d'abord, puis en coexistence, puis de côté
    const QStringList order { u"focus"_s, u"coexist"_s, u"dormant"_s };
    QVariantList windows;
    for (const QVariant &entry : m_controls.windows()) {
        if (order.contains(entry.toMap().value(u"spatial"_s).toString()))
            windows.append(entry);
    }
    std::stable_sort(windows.begin(), windows.end(), [&order](const QVariant &a, const QVariant &b) {
        return order.indexOf(a.toMap().value(u"spatial"_s).toString())
            < order.indexOf(b.toMap().value(u"spatial"_s).toString());
    });
    if (windows.isEmpty() && asleep.isEmpty())
        return { row(u"action-run"_s, tr("Aucune surface affichée"), tr("Nashi Spatial")) };
    const QHash<QString, QString> states {
        { u"focus"_s, tr("Au premier plan") }, { u"coexist"_s, tr("En coexistence") }, { u"dormant"_s, tr("De côté") },
    };
    QVariantList rows;
    for (const QVariant &entry : std::as_const(windows)) {
        const QVariantMap window = entry.toMap();
        const QString state = window.value(u"spatial"_s).toString();
        const QString id = window.value(u"desktopFileName"_s).toString();
        const QString title = window.value(u"title"_s).toString();
        // Un clic : ramener cette surface au premier plan
        rows.append(row(u"action-run"_s, title.isEmpty() ? id : title, states.value(state),
                        id.isEmpty() ? QString() : u"spatial.focus.id"_s, id));
    }
    return rows + asleep;
}

QString standardFolder(const QString &folded)
{
    return PathResolve::standardFolder(folded);
}

// Les dossiers du répertoire personnel qui portent ce nom, les moins profonds
// d'abord. Quelques niveaux seulement : la recherche ne doit pas se faire sentir
QStringList findFolders(const QString &folded)
{
    constexpr int MaxDepth = 4;
    constexpr int MaxVisited = 4000;
    static const QStringList skipped { u"node_modules"_s, u"target"_s, u"build"_s, u"venv"_s };
    QStringList found;
    QList<std::pair<QString, int>> queue { { QDir::homePath(), 0 } };
    int visited = 0;
    for (int at = 0; at < queue.size() && visited < MaxVisited && found.size() < 6; ++at) {
        const auto [path, depth] = queue.at(at);
        const QFileInfoList entries = QDir(path).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QFileInfo &entry : entries) {
            ++visited;
            if (entry.isSymLink())
                continue;
            if (IntentEngine::fold(entry.fileName()) == folded)
                found.append(entry.absoluteFilePath());
            if (depth + 1 < MaxDepth && !skipped.contains(entry.fileName()))
                queue.append({ entry.absoluteFilePath(), depth + 1 });
        }
    }
    return found;
}

// Le dossier demandé par son nom ou son chemin ; plusieurs : on demande lequel
ActionResult SystemCapabilities::withFolder(const QString &name, const QString &choiceKind,
    ActionResult (SystemCapabilities::*then)(const QString &))
{
    const QString wanted = name.trimmed();
    const QString folded = IntentEngine::fold(wanted);
    QString path = standardFolder(folded);
    if (path.isEmpty() && (wanted.contains(u'/') || wanted == u"~"_s)) {
        const QString found = PathResolve::resolve(wanted, QDir::homePath());
        if (QFileInfo(found).isDir())
            path = found;
    }
    if (path.isEmpty()) {
        const QStringList found = findFolders(folded);
        if (found.isEmpty())
            return failure(tr("Je ne trouve pas de dossier « %1 ».").arg(wanted));
        if (found.size() > 1) {
            ActionResult result { tr("Plusieurs dossiers correspondent. Lequel ?") };
            result.choiceKind = choiceKind;
            for (const QString &candidate : found)
                result.choices.append({ candidate, homeRelative(candidate) });
            return result;
        }
        path = found.first();
    }
    return (this->*then)(path);
}

ActionResult SystemCapabilities::openTerminal(const QString &name)
{
    return withFolder(name, u"terminal.path"_s, &SystemCapabilities::startTerminal);
}

// Un chemin tapé dans la ligne : un dossier s'ouvre dans Lieux, un fichier
// dans son application
ActionResult SystemCapabilities::openLocation(const QString &text)
{
    const QString path = PathResolve::resolve(text, QDir::homePath());
    if (path.isEmpty())
        return failure(tr("Je ne trouve pas « %1 ».").arg(text.trimmed()));
    return QFileInfo(path).isDir() ? showFolder(path) : openPath(path);
}

ActionResult SystemCapabilities::openFolder(const QString &name)
{
    return withFolder(name, u"folder.path"_s, &SystemCapabilities::showFolder);
}

ActionResult SystemCapabilities::showFolder(const QString &path)
{
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(path)))
        return failure(tr("Impossible d’ouvrir %1.").arg(homeRelative(path)));
    return { tr("J’ouvre %1.").arg(homeRelative(path)), {}, true };
}

ActionResult SystemCapabilities::startTerminal(const QString &path)
{
    const QString terminal = QStandardPaths::findExecutable(u"nashi-terminal"_s);
    const bool started = m_controls.startTerminal ? m_controls.startTerminal(path)
        : !terminal.isEmpty() && QProcess::startDetached(terminal, { u"--workdir"_s, path });
    if (!started)
        return failure(tr("Nashi Terminal est introuvable."));
    return { tr("J’ouvre le terminal dans %1.").arg(homeRelative(path)), {}, true };
}

namespace {

// Ce que le bureau ne ferme jamais en bloc : lui-même et sa session
bool isShell(const QString &desktopId)
{
    const QString id = desktopId.toLower();
    return id.isEmpty() || id.startsWith(u"org.nashi.desktop"_s) || id.startsWith(u"org.nashi.session"_s)
        || id.startsWith(u"org.nashi.greeter"_s) || id.startsWith(u"org.nashi.lockscreen"_s);
}

// « Netflix et Discord », « Netflix, Discord » : les noms à garder
QStringList splitNames(const QString &text)
{
    static const QRegularExpression separator(uR"(\s*(?:,|\bet\b|\band\b|&)\s*)"_s,
        QRegularExpression::CaseInsensitiveOption);
    QStringList names;
    for (const QString &name : text.split(separator, Qt::SkipEmptyParts)) {
        if (!name.trimmed().isEmpty())
            names.append(name.trimmed());
    }
    return names;
}

// Heure de démarrage du processus, pour ne pas viser un autre qui reprendrait
// le même numéro. 0 s'il n'existe plus
quint64 startTime(qint64 pid)
{
    QFile stat(u"/proc/%1/stat"_s.arg(pid));
    if (!stat.open(QIODevice::ReadOnly))
        return 0;
    const QByteArray data = stat.readAll();
    // Le nom (2e champ) est entre parenthèses et peut contenir des espaces
    const qsizetype close = data.lastIndexOf(')');
    if (close < 0)
        return 0;
    const QList<QByteArray> fields = data.mid(close + 2).split(' ');
    return fields.size() > 19 ? fields.at(19).toULongLong() : 0;
}

qint64 parentOf(qint64 pid)
{
    QFile stat(u"/proc/%1/stat"_s.arg(pid));
    if (!stat.open(QIODevice::ReadOnly))
        return 0;
    const QByteArray data = stat.readAll();
    const qsizetype close = data.lastIndexOf(')');
    const QList<QByteArray> fields = data.mid(close + 2).split(' ');
    return fields.size() > 1 ? fields.at(1).toLongLong() : 0;
}

// Le processus et tout ce qu'il a lancé
QList<qint64> processTree(qint64 root)
{
    QHash<qint64, QList<qint64>> children;
    const QStringList entries = QDir(u"/proc"_s).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &entry : entries) {
        bool number = false;
        const qint64 pid = entry.toLongLong(&number);
        if (number)
            children[parentOf(pid)].append(pid);
    }
    QList<qint64> tree { root };
    for (qsizetype at = 0; at < tree.size(); ++at)
        tree.append(children.value(tree.at(at)));
    return tree;
}

}

// Les applications qui ont une fenêtre, sans le bureau
QList<SystemCapabilities::RunningApp> SystemCapabilities::runningApps() const
{
    QList<RunningApp> apps;
    if (!m_controls.windows)
        return apps;
    for (const QVariant &entry : m_controls.windows()) {
        const QVariantMap window = entry.toMap();
        QString id = window.value(u"desktopFileName"_s).toString();
        if (isShell(id))
            continue;
        RunningApp *app = nullptr;
        for (RunningApp &known : apps) {
            if (known.id.compare(id, Qt::CaseInsensitive) == 0)
                app = &known;
        }
        if (!app) {
            const KService::Ptr service = KService::serviceByDesktopName(id);
            const QString title = window.value(u"title"_s).toString();
            RunningApp created;
            created.id = id;
            created.name = service ? service->name() : (title.isEmpty() ? id : title);
            apps.append(created);
            app = &apps.last();
        }
        const qint64 pid = window.value(u"pid"_s).toLongLong();
        app->titles.append(window.value(u"title"_s).toString());
        if (pid > 1 && !app->pids.contains(pid))
            app->pids.append(pid);
    }
    return apps;
}

// Tout sauf ce qu'on garde (« netflix et discord »)
QList<SystemCapabilities::RunningApp> SystemCapabilities::appsToClose(const QString &keep) const
{
    const QStringList keepNames = splitNames(keep);
    QList<RunningApp> result;
    for (const RunningApp &app : runningApps()) {
        bool kept = false;
        for (const QString &name : keepNames) {
            const QString wanted = IntentEngine::fold(name);
            bool match = IntentEngine::fold(app.name).contains(wanted) || IntentEngine::fold(app.id).contains(wanted);
            for (const KService::Ptr &service : matching(name))
                match = match || service->desktopEntryName().compare(app.id, Qt::CaseInsensitive) == 0;
            // « garde YouTube » : la fenêtre du navigateur qui le montre
            for (const QString &title : app.titles)
                match = match || IntentEngine::fold(title).contains(wanted);
            kept = kept || match;
        }
        if (!kept)
            result.append(app);
    }
    return result;
}

ActionResult SystemCapabilities::closeAll(const Intent &intent)
{
    if (!m_controls.closeWindows)
        return failure(tr("Le bureau Nashi ne répond pas : je ne vois pas les fenêtres."));
    const QList<RunningApp> apps = appsToClose(intent.value);
    if (apps.isEmpty())
        return failure(tr("Il n’y a rien à fermer."));
    QStringList names;
    for (const RunningApp &app : apps) {
        m_controls.closeWindows(app.id);
        names.append(app.name);
    }
    return { tr("Je ferme %1.").arg(names.join(u", "_s)) };
}

ActionResult SystemCapabilities::quitProcesses(const Intent &intent)
{
    const QString wanted = IntentEngine::fold(intent.value);
    QList<qint64> roots;
    QStringList names;
    QStringList ids;
    for (const KService::Ptr &service : matching(intent.value))
        ids.append(service->desktopEntryName());
    for (const RunningApp &app : runningApps()) {
        const bool match = ids.contains(app.id, Qt::CaseInsensitive)
            || IntentEngine::fold(app.name).contains(wanted) || IntentEngine::fold(app.id).contains(wanted);
        if (!match)
            continue;
        names.append(app.name);
        roots.append(app.pids);
    }
    if (roots.isEmpty())
        return failure(tr("Je ne vois pas « %1 » parmi les applications ouvertes.").arg(intent.value));

    // Le processus et ses enfants, jamais le bureau ni ce qui le porte
    QList<std::pair<qint64, quint64>> targets;
    const qint64 self = getpid();
    QSet<qint64> protectedPids { self };
    for (qint64 up = parentOf(self); up > 1 && !protectedPids.contains(up); up = parentOf(up))
        protectedPids.insert(up);
    for (const qint64 root : std::as_const(roots)) {
        for (const qint64 pid : processTree(root)) {
            if (pid > 1 && !protectedPids.contains(pid))
                targets.append({ pid, startTime(pid) });
        }
    }
    if (targets.isEmpty())
        return failure(tr("Je ne peux pas arrêter ces processus."));
    for (const auto &[pid, started] : std::as_const(targets))
        ::kill(static_cast<pid_t>(pid), SIGTERM);
    // Ceux qui ne répondent pas à la demande polie sont arrêtés ensuite
    QTimer::singleShot(2500, [targets] {
        for (const auto &[pid, started] : targets) {
            if (started != 0 && startTime(pid) == started)
                ::kill(static_cast<pid_t>(pid), SIGKILL);
        }
    });
    return { tr("J’arrête les processus de %1.").arg(names.join(u", "_s)) };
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

ActionResult SystemCapabilities::findFiles(const QString &text)
{
    const QString recent = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
        + u"/recently-used.xbel"_s;

    // « rapport dans downloads », « les pdf dans ~/Documents/thèse » : chercher
    // sous ce dossier seulement. Si ce qui suit « dans » n'est pas un dossier
    // (« cherche notes dans la nuit »), c'est toute la phrase qu'on cherche.
    QString query = text.trimmed();
    QString root = QDir::homePath();
    bool scoped = false;
    static const QRegularExpression inFolder(
        uR"(^(.+?)\s+(?:dans|in)\s+(?:(?:le|la|les|l'|mon|ma|mes|my|the)\s+)?(?:dossier\s+|folder\s+)?(.+)$)"_s,
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::UseUnicodePropertiesOption);
    const QRegularExpressionMatch scope = inFolder.match(query);
    if (scope.hasMatch()) {
        const QString folder = PathResolve::resolve(scope.captured(2), QDir::homePath());
        if (QFileInfo(folder).isDir()) {
            root = folder;
            query = scope.captured(1).trimmed();
            scoped = true;
            // « les pdf » : les fichiers s'appellent .pdf
            static const QRegularExpression article(uR"(^(?:les|des|mes|my|the|all)\s+)"_s,
                QRegularExpression::CaseInsensitiveOption);
            query.remove(article);
            static const QRegularExpression plural(u"^(pdf|png|jpe?g|gif|mp3|mp4|txt|zip|iso|csv|odt|docx?)s$"_s,
                QRegularExpression::CaseInsensitiveOption);
            if (plural.match(query).hasMatch())
                query.chop(1);
        }
    }

    const QStringList paths = LauncherSearch::findFiles(root, scoped ? QString() : recent, query, 8);
    if (paths.isEmpty()) {
        return failure(scoped ? tr("Aucun fichier trouvé pour « %1 » dans %2.").arg(query, homeRelative(root))
                              : tr("Aucun fichier trouvé pour « %1 ».").arg(query));
    }
    QStringList lines { scoped ? tr("Voici ce que j’ai trouvé dans %1 :").arg(homeRelative(root))
                               : tr("Voici ce que j’ai trouvé :") };
    for (const QString &path : paths)
        lines.append(homeRelative(path));
    return { lines.join(u'\n') };
}

}
