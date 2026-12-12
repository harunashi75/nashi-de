// Les réglages demandés dans la barre « Demande » : « bluetooth »,
// « apparence », « couleurs », « son », « écran », « notifications »,
// « réglages ». Chaque réponse est une liste de lignes qu'on choisit sans
// ouvrir l'application Réglages ; « keep » garde la barre ouverte, « active »
// marque le choix en cours, « swatch » montre une couleur d'accent.
#include "systemcapabilities.h"

#include "controls/audiocontrol.h"
#include "controls/bluetoothcontrol.h"
#include "controls/displaycontrol.h"
#include "controls/networkcontrol.h"
#include "thememanager.h"

#include <QTimer>

using namespace Qt::StringLiterals;

namespace Core {

namespace {

// Une ligne qui règle sans fermer la barre
QVariantMap setting(const QString &glyph, const QString &title, const QString &subtitle,
                    const QString &kind, const QString &value = {}, bool active = false)
{
    return { { u"glyph"_s, glyph }, { u"title"_s, title }, { u"subtitle"_s, subtitle },
             { u"kind"_s, kind }, { u"value"_s, value }, { u"ui"_s, QString() },
             { u"keep"_s, true }, { u"active"_s, active } };
}

// Une ligne d'information, ou qui ouvre autre chose
QVariantMap link(const QString &glyph, const QString &title, const QString &subtitle = {},
                 const QString &ui = {})
{
    return { { u"glyph"_s, glyph }, { u"title"_s, title }, { u"subtitle"_s, subtitle },
             { u"kind"_s, QString() }, { u"value"_s, QString() }, { u"ui"_s, ui },
             { u"keep"_s, ui.isEmpty() || ui.startsWith("ask:"_L1) } };
}

constexpr int NearbyShown = 6;
constexpr int DiscoveryTime = 30 * 1000;

}

void SystemCapabilities::registerPanels(NashiCore &core)
{
    Capability panels;
    panels.id = u"system.panels"_s;
    panels.title = tr("Réglages dans la barre");
    panels.kinds = { u"panel."_s };
    panels.answer = [this](const Intent &intent) { return answerPanel(intent); };
    // Demandé à Airi hors de la barre : la même liste, en texte
    panels.run = [this](const Intent &intent) {
        QStringList lines;
        for (const QVariant &row : answerPanel(intent))
            lines.append(row.toMap().value(u"title"_s).toString());
        return lines.isEmpty() ? ActionResult { tr("Rien à régler ici."), {}, false, true }
                               : ActionResult { lines.join(u'\n') };
    };
    // Une recherche d'appareils, seulement le temps de la réponse
    panels.prepare = [this](const Intent &intent) {
        BluetoothControl *bluetooth = m_controls.bluetooth;
        if (intent.kind != "panel.bluetooth"_L1 || !bluetooth)
            return;
        m_bluetoothError.clear();
        if (bluetooth->bluetoothEnabled() && !bluetooth->discovering()) {
            bluetooth->startDiscovery();
            QTimer::singleShot(DiscoveryTime, bluetooth, &BluetoothControl::stopDiscovery);
        }
    };
    core.add(panels);

    if (BluetoothControl *bluetooth = m_controls.bluetooth) {
        // Avant les watch : la réponse relue voit déjà le message
        QObject::connect(bluetooth, &BluetoothControl::errorOccurred, bluetooth,
                         [this](const QString &message) { m_bluetoothError = message; });
        core.watch(bluetooth, &BluetoothControl::errorOccurred);
        core.watch(bluetooth, &BluetoothControl::bluetoothDevicesChanged);
        core.watch(bluetooth, &BluetoothControl::bluetoothEnabledChanged);
        core.watch(bluetooth, &BluetoothControl::discoveringChanged);
        core.watch(bluetooth, &BluetoothControl::pairingPromptChanged);
    }
    if (m_controls.audio) {
        core.watch(m_controls.audio, &AudioControl::outputsChanged);
        core.watch(m_controls.audio, &AudioControl::volumeChanged);
        core.watch(m_controls.audio, &AudioControl::mutedChanged);
    }
    if (m_controls.display)
        core.watch(m_controls.display, &DisplayControl::brightnessChanged);
    if (ThemeManager *theme = m_controls.theme) {
        core.watch(theme, &ThemeManager::modeChanged);
        core.watch(theme, &ThemeManager::paletteChanged);
        core.watch(theme, &ThemeManager::doNotDisturbChanged);
        core.watch(theme, &ThemeManager::notificationBannersChanged);
        core.watch(theme, &ThemeManager::airiNotificationsChanged);
    }
}

QVariantList SystemCapabilities::answerPanel(const Intent &intent) const
{
    const QString panel = intent.kind.mid(6);
    if (panel == "bluetooth"_L1)
        return bluetoothPanel();
    if (panel == "appearance"_L1 || panel == "accent"_L1)
        return appearancePanel(panel == "appearance"_L1);
    if (panel == "sound"_L1)
        return soundPanel();
    if (panel == "display"_L1)
        return displayPanel();
    if (panel == "notifications"_L1)
        return notificationsPanel();
    if (panel != "settings"_L1)
        return {};
    return {
        link(u"settings-network"_s, tr("Wi-Fi et réseau"), {}, u"ask:wifi"_s),
        link(u"settings-bluetooth"_s, tr("Bluetooth"), {}, u"ask:bluetooth"_s),
        link(u"settings-appearance"_s, tr("Apparence"), {}, u"ask:apparence"_s),
        link(u"settings-sound"_s, tr("Son"), {}, u"ask:son"_s),
        link(u"settings-display"_s, tr("Écran"), {}, u"ask:ecran"_s),
        link(u"settings-notifications"_s, tr("Notifications"), {}, u"ask:notifications"_s),
        link(u"shell-settings"_s, tr("Tous les réglages"), tr("Réglages"), u"settings:"_s),
    };
}

QVariantList SystemCapabilities::bluetoothPanel() const
{
    BluetoothControl *bluetooth = m_controls.bluetooth;
    if (!bluetooth || !bluetooth->bluetoothAvailable())
        return { link(u"shell-bluetooth-off"_s, tr("Pas de Bluetooth sur cet ordinateur")) };

    const QString glyph = u"shell-bluetooth"_s;
    const QString more = u"settings:bluetooth"_s;
    QVariantList rows;

    const QVariantMap prompt = bluetooth->pairingPrompt();
    const QString type = prompt.value(u"type"_s).toString();
    const QString code = prompt.value(u"code"_s).toString();
    if (type == "confirm"_L1) {
        rows.append(setting(glyph, code.isEmpty() ? tr("Autoriser le jumelage") : tr("Confirmer le code %1").arg(code),
                            tr("Jumelage"), u"bluetooth.answer"_s, code));
        rows.append(setting(glyph, tr("Refuser"), tr("Jumelage"), u"bluetooth.cancel"_s));
    } else if (type == "display"_L1) {
        rows.append(link(glyph, tr("Tape %1 sur l’appareil, puis Entrée").arg(code), tr("Jumelage")));
    } else if (!type.isEmpty()) {
        rows.append(link(glyph, tr("Cet appareil demande un code : passe par Réglages"), tr("Jumelage"), more));
        rows.append(setting(glyph, tr("Annuler le jumelage"), tr("Jumelage"), u"bluetooth.cancel"_s));
    }
    if (!m_bluetoothError.isEmpty())
        rows.append(link(u"shell-bluetooth-off"_s, m_bluetoothError));

    if (!bluetooth->bluetoothEnabled()) {
        rows.append(setting(u"shell-bluetooth-off"_s, tr("Activer le Bluetooth"), tr("Désactivé"), u"bluetooth.on"_s));
        rows.append(link(u"settings-bluetooth"_s, tr("Réglages Bluetooth"), {}, more));
        return rows;
    }

    const QVariantList devices = bluetooth->bluetoothDevices();
    // En tête, une ligne qui ne change rien : Entrée ne déconnecte pas une
    // souris par mégarde
    if (rows.isEmpty())
        rows.append(link(glyph, tr("Bluetooth activé"), tr("Réglages"), more));
    for (const QVariant &entry : devices) {
        const QVariantMap device = entry.toMap();
        if (!device.value(u"paired"_s).toBool())
            continue;
        const bool connected = device.value(u"connected"_s).toBool();
        const int battery = device.value(u"battery"_s).toInt();
        const QString state = !connected ? tr("Se connecter")
            : battery >= 0 ? tr("Connecté · %1 % · déconnecter").arg(battery) : tr("Connecté · déconnecter");
        rows.append(setting(glyph, device.value(u"name"_s).toString(), state,
                            connected ? u"bluetooth.disconnect"_s : u"bluetooth.connect"_s,
                            device.value(u"address"_s).toString(), connected));
    }
    int nearby = 0;
    for (const QVariant &entry : devices) {
        const QVariantMap device = entry.toMap();
        const QString address = device.value(u"address"_s).toString();
        QString name = device.value(u"name"_s).toString();
        // Sans nom, BlueZ donne l'adresse : rien à reconnaître là-dedans
        if (device.value(u"paired"_s).toBool() || name.isEmpty()
            || name.compare(QString(address).replace(u':', u'-'), Qt::CaseInsensitive) == 0 || name == address)
            continue;
        rows.append(setting(glyph, name, tr("Jumeler"), u"bluetooth.pair"_s, address));
        if (++nearby == NearbyShown)
            break;
    }
    rows.append(bluetooth->discovering()
        ? link(glyph, tr("Recherche des appareils…"))
        : setting(glyph, tr("Chercher de nouveaux appareils"), {}, u"bluetooth.scan"_s));
    rows.append(setting(u"shell-bluetooth-off"_s, tr("Désactiver le Bluetooth"), tr("Activé"), u"bluetooth.off"_s));
    return rows;
}

QVariantList SystemCapabilities::appearancePanel(bool modes) const
{
    ThemeManager *theme = m_controls.theme;
    if (!theme)
        return {};
    QVariantList rows;
    if (modes) {
        const QString mode = theme->mode();
        rows.append(setting(u"shell-moon"_s, tr("Mode sombre"), tr("Apparence"), u"theme.dark"_s, {}, mode == "dark"_L1));
        rows.append(setting(u"shell-sun"_s, tr("Mode clair"), tr("Apparence"), u"theme.light"_s, {}, mode == "light"_L1));
        rows.append(setting(u"settings-appearance"_s, tr("Automatique selon l’heure"), tr("Apparence"),
                            u"theme.auto"_s, {}, mode == "auto"_L1));
    }
    const QHash<QString, QString> names {
        { u"lilac"_s, tr("Lilas") }, { u"mint"_s, tr("Menthe") }, { u"rose"_s, tr("Rose") },
        { u"sky"_s, tr("Ciel") }, { u"sun"_s, tr("Soleil") },
    };
    for (const QString &palette : theme->palettes()) {
        QVariantMap accent = setting(u"settings-appearance"_s, names.value(palette, palette), tr("Couleur d’accent"),
                                     u"accent"_s, palette, theme->palette() == palette);
        accent.insert(u"swatch"_s, palette);
        rows.append(accent);
    }
    rows.append(link(u"settings-appearance"_s, tr("Fond d’écran et plus"), tr("Réglages"), u"settings:appearance"_s));
    return rows;
}

QVariantList SystemCapabilities::soundPanel() const
{
    AudioControl *audio = m_controls.audio;
    if (!audio)
        return {};
    const bool muted = audio->muted();
    const QString level = muted ? tr("Son coupé") : tr("Volume à %1 %").arg(audio->volume());
    // En tête : l'état (Entrée ouvre les Réglages sans rien changer)
    QVariantList rows { link(u"settings-sound"_s, level, tr("Réglages"), u"settings:sound"_s) };
    for (const QVariant &entry : audio->outputs()) {
        const QVariantMap output = entry.toMap();
        const bool active = output.value(u"active"_s).toBool();
        rows.append(setting(u"settings-sound"_s, output.value(u"description"_s).toString(),
                            active ? tr("Sortie utilisée") : tr("Utiliser cette sortie"), u"sound.output"_s,
                            output.value(u"name"_s).toString(), active));
    }
    rows.append(setting(u"settings-sound"_s, tr("Plus fort"), level, u"volume.up"_s));
    rows.append(setting(u"settings-sound"_s, tr("Moins fort"), level, u"volume.down"_s));
    rows.append(setting(u"settings-sound"_s, muted ? tr("Remettre le son") : tr("Couper le son"), level,
                        muted ? u"mute.off"_s : u"mute.on"_s));
    return rows;
}

QVariantList SystemCapabilities::displayPanel() const
{
    if (!m_controls.display || !m_controls.display->brightnessAvailable()) {
        return { link(u"settings-display"_s, tr("Résolution, écrans et lumière nuit"), tr("Réglages"),
                      u"settings:display"_s) };
    }
    const QString level = tr("Luminosité à %1 %").arg(m_controls.display->brightness());
    return {
        link(u"settings-display"_s, level, tr("Réglages"), u"settings:display"_s),
        setting(u"shell-sun"_s, tr("Plus lumineux"), level, u"brightness.up"_s),
        setting(u"shell-moon"_s, tr("Moins lumineux"), level, u"brightness.down"_s),
    };
}

QVariantList SystemCapabilities::notificationsPanel() const
{
    ThemeManager *theme = m_controls.theme;
    if (!theme)
        return {};
    const bool calm = theme->doNotDisturb();
    const bool banners = theme->notificationBanners();
    const bool spoken = theme->airiNotifications();
    return {
        setting(u"shell-bell-off"_s, calm ? tr("Désactiver le mode calme") : tr("Activer le mode calme"),
                tr("Notifications"), calm ? u"dnd.off"_s : u"dnd.on"_s, {}, calm),
        setting(u"settings-notifications"_s, tr("Annoncer les notifications"),
                banners ? tr("Activé") : tr("Désactivé"),
                banners ? u"notifications.banners.off"_s : u"notifications.banners.on"_s, {}, banners),
        setting(u"settings-notifications"_s, tr("C’est Airi qui les dit"),
                spoken ? tr("Activé") : tr("Désactivé"),
                spoken ? u"airi.notifications.off"_s : u"airi.notifications.on"_s, {}, spoken),
        link(u"settings-notifications"_s, tr("Réglages des notifications"), tr("Réglages"),
             u"settings:notifications"_s),
    };
}

}
