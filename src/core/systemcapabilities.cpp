#include "systemcapabilities.h"

#include "systemcommon.h"

#include "controls/audiocontrol.h"
#include "controls/bluetoothcontrol.h"
#include "controls/displaycontrol.h"
#include "controls/mediacontrol.h"
#include "controls/networkcontrol.h"
#include "controls/powercontrol.h"
#include "controls/wifinetworks.h"
#include "thememanager.h"


#include <QDateTime>
#include <QLocale>
#include <QProcess>
#include <QTimer>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace Core {

namespace {

constexpr int Step = 10;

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
    session.kinds = { u"session.lock"_s, u"session.suspend"_s, u"session.hibernate"_s, u"session.logout"_s,
                      u"session.reboot"_s, u"session.poweroff"_s };
    session.sensitive = { u"session.logout"_s, u"session.reboot"_s, u"session.poweroff"_s };
    session.sensitiveWhenCorrected = { u"session."_s };
    session.question = [](const Intent &intent) {
        return intent.kind == "session.reboot"_L1 ? tr("Redémarrer l’ordinateur ? (oui / non)")
            : intent.kind == "session.poweroff"_L1 ? tr("Éteindre l’ordinateur ? (oui / non)")
            : intent.kind == "session.logout"_L1 ? tr("Fermer la session ? (oui / non)")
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
            : kind == "session.hibernate"_L1 ? control->canHibernate()
            : kind == "session.logout"_L1 ? true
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
    if (kind == "session.hibernate"_L1) {
        power.hibernate();
        return { tr("Mise en veille prolongée.") };
    }
    if (kind == "session.logout"_L1)
        power.logout();
    else if (kind == "session.reboot"_L1)
        power.reboot();
    else
        power.powerOff();
    return { tr("À tout de suite !") };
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

}
