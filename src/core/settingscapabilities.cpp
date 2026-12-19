// Les réglages, en interface éphémère : chaque réglage déclare ce qu'il sait
// montrer (controls.h), et le bureau le dessine au milieu de l'écran le temps
// d'en avoir besoin. « son » donne le volume, la sortie et le micro ;
// « bluetooth » l'interrupteur et les appareils ; « thème » le mode et la
// couleur. Chaque geste revient à Core comme une demande ordinaire.
//
// Dans la barre « Demande », « son », « bluetooth », « apparence »… ne
// donnent plus une liste de lignes : une seule, qui ouvre le contrôle.
#include "systemcapabilities.h"

#include "intentengine.h"

#include "controls.h"
#include "controls/audiocontrol.h"
#include "controls/bluetoothcontrol.h"
#include "controls/displaycontrol.h"
#include "controls/mediacontrol.h"
#include "controls/networkcontrol.h"
#include "controls/wifinetworks.h"
#include "thememanager.h"

#include <QCoreApplication>
#include <QRegularExpression>
#include <QTimer>

using namespace Qt::StringLiterals;

namespace Core {

namespace {

// Une ligne d'information, ou qui ouvre autre chose
QVariantMap link(const QString &glyph, const QString &title, const QString &subtitle = {},
                 const QString &ui = {})
{
    return { { u"glyph"_s, glyph }, { u"title"_s, title }, { u"subtitle"_s, subtitle },
             { u"kind"_s, QString() }, { u"value"_s, QString() }, { u"ui"_s, ui },
             { u"keep"_s, ui.isEmpty() || ui.startsWith("ask:"_L1) } };
}

constexpr int NearbyShown = 6;
constexpr int NetworksShown = 5;
constexpr int DiscoveryTime = 30 * 1000;

// Les couleurs d'accent (kit/Theme.qml), pour les points du choix
const QHash<QString, QString> &accentColors()
{
    static const QHash<QString, QString> colors {
        { u"lilac"_s, u"#b7a8ff"_s }, { u"mint"_s, u"#8fd3c1"_s }, { u"rose"_s, u"#f0a3a3"_s },
        { u"sky"_s, u"#9cc3f5"_s }, { u"sun"_s, u"#e6b980"_s },
    };
    return colors;
}

}

namespace {

// Les pages de Nashi Réglages (apps/settings/qml/Main.qml) : leur titre et
// des mots pour les retrouver, à traduire comme le reste
struct SettingsPage {
    const char *id;
    const char *title;
    const char *words;
};

const SettingsPage settingsPages[] = {
    { "appearance", QT_TRANSLATE_NOOP("SystemCapabilities", "Apparence"), QT_TRANSLATE_NOOP("SystemCapabilities", "thème couleurs accent fond d’écran sombre clair") },
    { "desktop", QT_TRANSLATE_NOOP("SystemCapabilities", "Bureau"), QT_TRANSLATE_NOOP("SystemCapabilities", "écran de repos ligne d’intention") },
    { "windows", QT_TRANSLATE_NOOP("SystemCapabilities", "Fenêtres"), QT_TRANSLATE_NOOP("SystemCapabilities", "spatial alt tab mosaïque effets règles") },
    { "network", QT_TRANSLATE_NOOP("SystemCapabilities", "Réseau"), QT_TRANSLATE_NOOP("SystemCapabilities", "wi-fi wifi internet vpn dns ethernet") },
    { "bluetooth", QT_TRANSLATE_NOOP("SystemCapabilities", "Bluetooth"), QT_TRANSLATE_NOOP("SystemCapabilities", "appareils casque") },
    { "web", QT_TRANSLATE_NOOP("SystemCapabilities", "Web"), QT_TRANSLATE_NOOP("SystemCapabilities", "nashi web navigateur moteur de recherche") },
    { "display", QT_TRANSLATE_NOOP("SystemCapabilities", "Affichage"), QT_TRANSLATE_NOOP("SystemCapabilities", "écran écrans résolution échelle luminosité veilleuse") },
    { "sound", QT_TRANSLATE_NOOP("SystemCapabilities", "Son"), QT_TRANSLATE_NOOP("SystemCapabilities", "audio volume micro haut-parleurs sorties") },
    { "printers", QT_TRANSLATE_NOOP("SystemCapabilities", "Imprimantes"), QT_TRANSLATE_NOOP("SystemCapabilities", "imprimante impression") },
    { "region", QT_TRANSLATE_NOOP("SystemCapabilities", "Langue, région et heure"), QT_TRANSLATE_NOOP("SystemCapabilities", "langue région heure date fuseau formats") },
    { "airi", QT_TRANSLATE_NOOP("SystemCapabilities", "Airi"), QT_TRANSLATE_NOOP("SystemCapabilities", "souvenirs rappels assistante") },
    { "notifications", QT_TRANSLATE_NOOP("SystemCapabilities", "Notifications"), QT_TRANSLATE_NOOP("SystemCapabilities", "ne pas déranger alertes") },
    { "power", QT_TRANSLATE_NOOP("SystemCapabilities", "Énergie"), QT_TRANSLATE_NOOP("SystemCapabilities", "veille batterie capot alimentation") },
    { "keyboard", QT_TRANSLATE_NOOP("SystemCapabilities", "Clavier et souris"), QT_TRANSLATE_NOOP("SystemCapabilities", "clavier souris pavé tactile disposition gestes") },
    { "shortcuts", QT_TRANSLATE_NOOP("SystemCapabilities", "Raccourcis"), QT_TRANSLATE_NOOP("SystemCapabilities", "raccourcis clavier touches") },
    { "account", QT_TRANSLATE_NOOP("SystemCapabilities", "Compte"), QT_TRANSLATE_NOOP("SystemCapabilities", "profil mot de passe utilisateur") },
    { "accessibility", QT_TRANSLATE_NOOP("SystemCapabilities", "Accessibilité"), QT_TRANSLATE_NOOP("SystemCapabilities", "confort visuel animations contraste") },
    { "startup", QT_TRANSLATE_NOOP("SystemCapabilities", "Démarrage"), QT_TRANSLATE_NOOP("SystemCapabilities", "démarrage connexion autostart") },
    { "default-apps", QT_TRANSLATE_NOOP("SystemCapabilities", "Applications par défaut"), QT_TRANSLATE_NOOP("SystemCapabilities", "navigateur courrier par défaut") },
    { "memory", QT_TRANSLATE_NOOP("SystemCapabilities", "Mémoire"), QT_TRANSLATE_NOOP("SystemCapabilities", "historique oublier") },
    { "permissions", QT_TRANSLATE_NOOP("SystemCapabilities", "Permissions"), QT_TRANSLATE_NOOP("SystemCapabilities", "autorisations programmes") },
    { "updates", QT_TRANSLATE_NOOP("SystemCapabilities", "Mises à jour"), QT_TRANSLATE_NOOP("SystemCapabilities", "mise à jour dépôts paquets") },
    { "about", QT_TRANSLATE_NOOP("SystemCapabilities", "À propos"), QT_TRANSLATE_NOOP("SystemCapabilities", "version système informations") },
};

// Ce qu'on compare : sans accents ni majuscules, articles retirés
QString pageWords(const QString &text)
{
    static const QRegularExpression articles(u"^(?:(?:les|le|la|l'|du|de la|de|des|d'|mes|mon|ma|the|my) +)+"_s);
    return IntentEngine::fold(text.simplified()).remove(articles).trimmed();
}

// Le titre d'une page, dans la langue de l'écran
QString pageTitle(const QString &id)
{
    for (const SettingsPage &page : settingsPages) {
        if (id == QLatin1StringView(page.id))
            return QCoreApplication::translate("SystemCapabilities", page.title);
    }
    return id;
}

}

QString SystemCapabilities::settingsPage(const QString &name)
{
    const QString wanted = pageWords(name);
    if (wanted.isEmpty())
        return {};
    const auto names = [](const SettingsPage &page) {
        return QStringList { pageWords(tr(page.title)), pageWords(QString::fromUtf8(page.title)),
                             QString::fromLatin1(page.id), QString::fromLatin1(page.id).replace(u'-', u' ') };
    };
    // Le nom exact, puis un nom qui contient ce qu'on cherche (« clavier »
    // dans « clavier et souris »), puis un mot-clé
    for (const SettingsPage &page : settingsPages) {
        if (names(page).contains(wanted))
            return QString::fromLatin1(page.id);
    }
    for (const SettingsPage &page : settingsPages) {
        for (const QString &title : names(page)) {
            if (title.split(u' ').contains(wanted) || wanted.split(u' ').contains(title))
                return QString::fromLatin1(page.id);
        }
    }
    for (const SettingsPage &page : settingsPages) {
        const QStringList words = pageWords(tr(page.words)).split(u' ') + pageWords(QString::fromUtf8(page.words)).split(u' ');
        if (words.contains(wanted))
            return QString::fromLatin1(page.id);
    }
    return {};
}

void SystemCapabilities::registerPanels(NashiCore &core)
{
    m_core = &core;

    // « ouvre les réglages réseau », « open network settings »
    Capability pages;
    pages.id = u"system.settings"_s;
    pages.title = tr("Pages de Réglages");
    pages.kinds = { u"settings.page"_s };
    pages.run = [this](const Intent &intent) {
        const QString page = settingsPage(intent.value);
        if (page.isEmpty()) {
            ActionResult result { tr("Je ne connais pas de réglages « %1 ».").arg(intent.value) };
            result.failed = true;
            return result;
        }
        if (m_controls.openSettings)
            m_controls.openSettings(page);
        return ActionResult { tr("J’ouvre les réglages « %1 ».").arg(pageTitle(page)), {}, true };
    };
    pages.answer = [](const Intent &intent) {
        const QString page = settingsPage(intent.value);
        if (page.isEmpty())
            return QVariantList();
        return QVariantList { link(u"shell-settings"_s, pageTitle(page), tr("Réglages"), u"settings:"_s + page) };
    };
    core.add(pages);

    Capability panels;
    panels.id = u"system.panels"_s;
    panels.title = tr("Réglages dans la barre");
    panels.kinds = { u"panel."_s };
    panels.answer = [this](const Intent &intent) { return answerPanel(intent); };
    // Demandé à Airi hors de la barre : le contrôle apparaît, et elle le dit
    panels.run = [this](const Intent &intent) {
        const QString panel = intent.kind.mid(6);
        if (panel == "settings"_L1)
            return ActionResult { tr("Dis « son », « écran », « bluetooth », « wifi », « apparence » ou « notifications ».") };
        static const QHash<QString, QString> names {
            { u"sound"_s, u"son"_s }, { u"display"_s, u"lumière"_s }, { u"bluetooth"_s, u"bluetooth"_s },
            { u"appearance"_s, u"thème"_s }, { u"accent"_s, u"accent"_s }, { u"notifications"_s, u"notifications"_s },
        };
        return m_core->execute({ u"control"_s, names.value(panel) }, true);
    };
    core.add(panels);
    registerControls(core);
}

QVariantList SystemCapabilities::answerPanel(const Intent &intent) const
{
    const QString panel = intent.kind.mid(6);
    const auto open = [this](const QString &name) { return m_core->answers(u"control"_s, name); };
    if (panel == "sound"_L1)
        return open(u"son"_s);
    if (panel == "display"_L1)
        return open(u"lumière"_s);
    if (panel == "bluetooth"_L1)
        return open(u"bluetooth"_s);
    if (panel == "appearance"_L1)
        return open(u"thème"_s);
    if (panel == "accent"_L1)
        return open(u"accent"_s);
    if (panel == "notifications"_L1)
        return open(u"notifications"_s);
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

void SystemCapabilities::registerControls(NashiCore &core)
{
    Capability controls;
    controls.id = u"system.controls"_s;
    controls.title = tr("Réglages éphémères");
    // Chaque contrôle, et les demandes qui le montrent une fois faites
    controls.controls = {
        { u"volume"_s, tr("Volume"), { u"volume"_s, u"volume."_s, u"mute."_s } },
        { u"son"_s, tr("Son"), { u"sound."_s } },
        { u"micro"_s, tr("Micro"), { u"mic."_s } },
        { u"lumière"_s, tr("Lumière"), { u"brightness"_s, u"brightness."_s } },
        { u"veilleuse"_s, tr("Veilleuse"), { u"nightlight."_s } },
        { u"bluetooth"_s, tr("Bluetooth"), { u"bluetooth.on"_s, u"bluetooth.off"_s } },
        { u"wifi"_s, tr("Wi-Fi"), { u"wifi.on"_s, u"wifi.off"_s } },
        { u"thème"_s, tr("Thème"), { u"theme."_s } },
        { u"accent"_s, tr("Couleur"), { u"accent"_s } },
        { u"notifications"_s, tr("Notifications"), { u"dnd."_s, u"notifications."_s, u"airi.notifications."_s } },
        { u"lecture"_s, tr("Lecture"), { u"playpause"_s, u"media."_s } },
    };
    controls.control = [this](const QString &name) { return controlParts(name); };
    // Ce qu'il faut chercher quand il apparaît : appareils, réseaux
    controls.prepare = [this](const Intent &intent) {
        if (intent.kind != "control"_L1)
            return;
        BluetoothControl *bluetooth = m_controls.bluetooth;
        if (intent.value == "bluetooth"_L1 && bluetooth) {
            m_bluetoothError.clear();
            if (bluetooth->bluetoothEnabled() && !bluetooth->discovering()) {
                bluetooth->startDiscovery();
                QTimer::singleShot(DiscoveryTime, bluetooth, &BluetoothControl::stopDiscovery);
            }
        }
        if (intent.value == "wifi"_L1 && m_controls.wifi)
            m_controls.wifi->scan();
    };
    core.add(controls);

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
        core.watch(m_controls.audio, &AudioControl::microphoneChanged);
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

QVariantList SystemCapabilities::controlParts(const QString &name) const
{
    using namespace Core::Controls;
    if (name == "volume"_L1)
        return m_controls.audio ? QVariantList { volumePart() } : QVariantList {};
    if (name == "son"_L1) {
        if (!m_controls.audio)
            return {};
        QVariantList parts { volumePart() };
        const QVariantList outputs = m_controls.audio->outputs();
        if (outputs.size() > 1) {
            QVariantList options;
            for (const QVariant &entry : outputs) {
                const QVariantMap output = entry.toMap();
                options.append(option(output.value(u"description"_s).toString(), u"sound.output"_s,
                                      output.value(u"name"_s).toString(), output.value(u"active"_s).toBool()));
            }
            parts.append(choice(u"output"_s, tr("sortie"), options));
        }
        const QVariantMap microphone = microphonePart();
        if (!microphone.isEmpty())
            parts.append(microphone);
        return parts;
    }
    if (name == "micro"_L1) {
        const QVariantMap microphone = microphonePart();
        return microphone.isEmpty() ? QVariantList {} : QVariantList { microphone };
    }
    if (name == u"lumière"_s) {
        QVariantList parts;
        if (m_controls.display && m_controls.display->brightnessAvailable()) {
            const int level = m_controls.display->brightness();
            parts.append(Core::Controls::level(u"brightness"_s, tr("lumière"), level, QString::number(level),
                                         u"brightness"_s, 5));
        }
        const QVariantMap night = nightLightPart();
        if (!night.isEmpty())
            parts.append(night);
        return parts;
    }
    if (name == "veilleuse"_L1) {
        const QVariantMap night = nightLightPart();
        return night.isEmpty() ? QVariantList {} : QVariantList { night };
    }
    if (name == "bluetooth"_L1)
        return bluetoothParts();
    if (name == "wifi"_L1)
        return wifiParts();
    if (name == u"thème"_s) {
        ThemeManager *theme = m_controls.theme;
        if (!theme)
            return {};
        const QString mode = theme->mode();
        return {
            choice(u"mode"_s, tr("thème"), {
                option(tr("nuit"), u"theme.dark"_s, {}, mode == "dark"_L1),
                option(tr("jour"), u"theme.light"_s, {}, mode == "light"_L1),
                option(tr("selon l’heure"), u"theme.auto"_s, {}, mode == "auto"_L1),
            }),
            accentPart(),
        };
    }
    if (name == "accent"_L1)
        return m_controls.theme ? QVariantList { accentPart() } : QVariantList {};
    if (name == "notifications"_L1)
        return notificationParts();
    if (name == "lecture"_L1)
        return playerParts();
    return {};
}

QVariantMap SystemCapabilities::volumePart() const
{
    const bool muted = m_controls.audio->muted();
    const int volume = m_controls.audio->volume();
    return Core::Controls::level(u"volume"_s, tr("volume"), muted ? 0 : volume,
                           muted ? tr("coupé") : QString::number(volume), u"volume"_s);
}

QVariantMap SystemCapabilities::microphonePart() const
{
    if (!m_controls.audio || m_controls.audio->microphone() < 0)
        return {};
    return Core::Controls::toggle(u"microphone"_s, tr("micro"), m_controls.audio->microphone() == 1,
                            { tr("coupé", "micro"), tr("ouvert", "micro") }, u"mic.on"_s, u"mic.off"_s);
}

QVariantMap SystemCapabilities::nightLightPart() const
{
    const int state = m_controls.nightLight ? m_controls.nightLight() : -1;
    if (state < 0)
        return {};
    return Core::Controls::toggle(u"nightlight"_s, tr("veilleuse"), state == 1, { tr("éteinte"), tr("allumée") },
                            u"nightlight.on"_s, u"nightlight.off"_s,
                            state == 1 ? tr("Des couleurs plus chaudes, pour le soir") : QString());
}

QVariantMap SystemCapabilities::accentPart() const
{
    ThemeManager *theme = m_controls.theme;
    const QHash<QString, QString> names {
        { u"lilac"_s, tr("lilas") }, { u"mint"_s, tr("menthe") }, { u"rose"_s, tr("rose") },
        { u"sky"_s, tr("ciel") }, { u"sun"_s, tr("soleil") },
    };
    QVariantList options;
    for (const QString &palette : theme->palettes())
        options.append(Core::Controls::option(names.value(palette, palette), u"accent"_s, palette,
                                        theme->palette() == palette, accentColors().value(palette, u"#b7a8ff"_s)));
    return Core::Controls::choice(u"accent"_s, tr("couleur"), options);
}

QVariantList SystemCapabilities::bluetoothParts() const
{
    using namespace Core::Controls;
    BluetoothControl *bluetooth = m_controls.bluetooth;
    if (!bluetooth || !bluetooth->bluetoothAvailable())
        return { info(u"bluetooth"_s, tr("bluetooth"), tr("absent"), {}, tr("Pas de Bluetooth sur cet ordinateur")) };

    const bool enabled = bluetooth->bluetoothEnabled();
    const QVariantList devices = bluetooth->bluetoothDevices();
    QStringList connected;
    for (const QVariant &entry : devices) {
        const QVariantMap device = entry.toMap();
        if (device.value(u"connected"_s).toBool())
            connected.append(device.value(u"name"_s).toString());
    }
    QVariantList parts { toggle(u"power"_s, tr("bluetooth"), enabled, { tr("éteint"), tr("allumé") },
                                u"bluetooth.on"_s, u"bluetooth.off"_s,
                                connected.isEmpty() ? QString() : tr("%1 connecté").arg(connected.join(u", "_s))) };
    if (!enabled)
        return parts;

    QVariantList items;
    // Un jumelage en cours passe avant tout
    const QVariantMap prompt = bluetooth->pairingPrompt();
    const QString type = prompt.value(u"type"_s).toString();
    const QString code = prompt.value(u"code"_s).toString();
    if (type == "confirm"_L1) {
        items.append(item(code.isEmpty() ? tr("Autoriser le jumelage") : tr("Confirmer le code %1").arg(code),
                          tr("jumelage"), u"bluetooth.answer"_s, code));
        items.append(item(tr("Refuser"), tr("jumelage"), u"bluetooth.cancel"_s));
    } else if (type == "display"_L1) {
        items.append(item(tr("Tape %1 sur l’appareil, puis Entrée").arg(code), tr("jumelage")));
    } else if (!type.isEmpty()) {
        items.append(item(tr("Cet appareil demande un code"), tr("Réglages"), {}, {}, false, u"settings:bluetooth"_s));
        items.append(item(tr("Annuler le jumelage"), tr("jumelage"), u"bluetooth.cancel"_s));
    }
    if (!m_bluetoothError.isEmpty())
        items.append(item(m_bluetoothError, {}));
    for (const QVariant &entry : devices) {
        const QVariantMap device = entry.toMap();
        if (!device.value(u"paired"_s).toBool())
            continue;
        const bool on = device.value(u"connected"_s).toBool();
        const int battery = device.value(u"battery"_s).toInt();
        const QString state = !on ? tr("se connecter") : battery >= 0 ? tr("connecté · %1 %").arg(battery) : tr("connecté");
        items.append(item(device.value(u"name"_s).toString(), state,
                          on ? u"bluetooth.disconnect"_s : u"bluetooth.connect"_s,
                          device.value(u"address"_s).toString(), on));
    }
    int nearby = 0;
    for (const QVariant &entry : devices) {
        const QVariantMap device = entry.toMap();
        const QString address = device.value(u"address"_s).toString();
        const QString name = device.value(u"name"_s).toString();
        // Sans nom, BlueZ donne l'adresse : rien à reconnaître là-dedans
        if (device.value(u"paired"_s).toBool() || name.isEmpty()
            || name.compare(QString(address).replace(u':', u'-'), Qt::CaseInsensitive) == 0 || name == address)
            continue;
        items.append(item(name, tr("jumeler"), u"bluetooth.pair"_s, address));
        if (++nearby == NearbyShown)
            break;
    }
    QVariantMap devicesPart = list(u"devices"_s, tr("appareils"), items,
                                   bluetooth->discovering() ? tr("recherche d’appareils…") : QString());
    if (!bluetooth->discovering())
        devicesPart.insert(u"actions"_s, QVariantList { action(tr("chercher d’autres appareils"), u"bluetooth.scan"_s) });
    parts.append(devicesPart);
    return parts;
}

QVariantList SystemCapabilities::wifiParts() const
{
    using namespace Core::Controls;
    if (!m_controls.network || !m_controls.network->wifiAvailable())
        return { info(u"wifi"_s, tr("wi-fi"), tr("absent"), {}, tr("Pas de Wi-Fi sur cet ordinateur")) };
    const bool enabled = m_controls.network->wifiEnabled();
    QVariantList parts { toggle(u"power"_s, tr("wi-fi"), enabled, { tr("éteint"), tr("allumé") },
                                u"wifi.on"_s, u"wifi.off"_s) };
    if (!enabled || !m_controls.wifi)
        return parts;
    QVariantList items;
    const QVariantList networks = m_controls.wifi->networks();
    for (int i = 0; i < networks.size() && i < NetworksShown; ++i) {
        const QVariantMap network = networks.at(i).toMap();
        const QString ssid = network.value(u"ssid"_s).toString();
        const bool active = network.value(u"active"_s).toBool();
        const bool known = network.value(u"known"_s).toBool();
        const bool secured = network.value(u"secured"_s).toBool();
        const QString state = active ? tr("connecté") : known ? tr("connu") : secured ? tr("protégé") : tr("ouvert", "réseau Wi-Fi");
        // Le mot de passe se tape dans la ligne d'intention
        if (active)
            items.append(item(ssid, state, {}, {}, true));
        else if (known || !secured)
            items.append(item(ssid, state, u"wifi.connect"_s, ssid));
        else
            items.append(item(ssid, state, {}, {}, false, u"password:"_s + ssid));
    }
    parts.append(list(u"networks"_s, tr("réseaux"), items, items.isEmpty() ? tr("recherche des réseaux…") : QString()));
    return parts;
}

QVariantList SystemCapabilities::notificationParts() const
{
    using namespace Core::Controls;
    ThemeManager *theme = m_controls.theme;
    if (!theme)
        return {};
    const bool calm = theme->doNotDisturb();
    return {
        toggle(u"calm"_s, tr("ne pas déranger"), calm, { tr("non"), tr("oui") }, u"dnd.on"_s, u"dnd.off"_s,
               calm ? tr("Airi garde les notifications pour plus tard") : QString()),
        toggle(u"banners"_s, tr("annoncer les notifications"), theme->notificationBanners(), { tr("non"), tr("oui") },
               u"notifications.banners.on"_s, u"notifications.banners.off"_s),
        toggle(u"spoken"_s, tr("c’est Airi qui les dit"), theme->airiNotifications(), { tr("non"), tr("oui") },
               u"airi.notifications.on"_s, u"airi.notifications.off"_s),
    };
}

QVariantList SystemCapabilities::playerParts() const
{
    using namespace Core::Controls;
    if (!m_controls.media)
        return {};
    const QVariantMap player = m_controls.media->player();
    const QString name = player.value(u"name"_s).toString();
    if (name.isEmpty())
        return { info(u"player"_s, tr("lecture"), tr("rien en cours")) };
    const QString title = player.value(u"title"_s).toString();
    const QString artist = player.value(u"artist"_s).toString();
    QVariantList actions;
    if (player.value(u"canPrevious"_s).toBool())
        actions.append(action(tr("précédent"), u"media.previous"_s));
    if (player.value(u"canPlayPause"_s).toBool())
        actions.append(action(player.value(u"playing"_s).toBool() ? tr("pause") : tr("lecture"), u"playpause"_s));
    if (player.value(u"canNext"_s).toBool())
        actions.append(action(tr("suivant"), u"media.next"_s));
    const QString text = title.isEmpty() ? name : artist.isEmpty() ? title : u"%1 — %2"_s.arg(artist, title);
    return { info(u"player"_s, tr("lecture"), text, actions) };
}

}
