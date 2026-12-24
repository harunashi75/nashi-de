#pragma once

#include "nashicore.h"

#include <QCoreApplication>

#include <QPair>

#include <functional>

class AudioControl;
class BluetoothControl;
class DisplayControl;
class MediaControl;
class NetworkControl;
class PowerControl;
class ThemeManager;
class WifiNetworks;

namespace Core {

// Les capacités du bureau : son, écran, réseau, thème, session,
// dossiers, applications, fenêtres (Spatial), capture. Elles agissent par les
// mêmes contrôles que le reste du bureau.
class SystemCapabilities
{
    Q_DECLARE_TR_FUNCTIONS(SystemCapabilities)

public:
    struct Controls {
        AudioControl *audio = nullptr;
        BluetoothControl *bluetooth = nullptr;
        DisplayControl *display = nullptr;
        MediaControl *media = nullptr;
        NetworkControl *network = nullptr;
        PowerControl *power = nullptr;
        WifiNetworks *wifi = nullptr;
        ThemeManager *theme = nullptr;
        // Les fenêtres, connues du TaskManager du bureau : nombre de fenêtres
        // d'une application, fermeture, et action de surface (Spatial)
        std::function<int(const QString &)> countWindows;
        std::function<int(const QString &)> closeWindows;
        std::function<int(const QString &, const QString &)> surfaceAction;
        // Nashi Spatial : activé ou non, l'activer, et les fenêtres avec leur
        // état (« spatial » : focus, coexist ou dormant)
        std::function<bool()> spatialEnabled;
        std::function<void(bool)> setSpatialEnabled;
        std::function<QVariantList()> windows;
        // Nashi Spatial, hibernation (Activities) : endort la fenêtre d'une
        // application (ou « window:<id> ») et rend un Hibernation ; « key »
        // reçoit de quoi la réveiller. Les surfaces endormies { key, title,
        // app, slept }, la plus récente d'abord, et en réveiller une
        std::function<int(const QString &target, QString *key)> hibernate;
        std::function<QVariantList()> asleep;
        std::function<bool(const QString &key)> wake;
        // Ouvre Nashi Terminal dans ce dossier ; absent : lance nashi-terminal
        std::function<bool(const QString &)> startTerminal;
        // La veilleuse de KWin : -1 absente, 0 éteinte, 1 allumée ; l'allumer
        std::function<int()> nightLight;
        std::function<void(bool)> setNightLight;
        // Ouvre Nashi Réglages sur une page (« network »)
        std::function<void(const QString &)> openSettings;
        // Le nom de l'espace où l'on est (« Espace 2 » s'il n'en a pas), et le
        // nommer ; vide : lui retirer son nom
        std::function<QString()> spaceName;
        std::function<void(const QString &)> nameSpace;
    };

    // Une page de Réglages d'après son nom, dans la langue de l'écran, en
    // français ou par son identifiant (« réseau », « network », « wifi ») ;
    // vide si aucune
    static QString settingsPage(const IntentEngine &engine, const QString &name);

    // Ce que rend Controls::hibernate
    enum Hibernation { NotOpen, Falling, Incompatible, Busy };

    explicit SystemCapabilities(const Controls &controls);

    void registerIn(NashiCore &core);

private:
    // Les réglages dans la barre (settingscapabilities.cpp)
    void registerPanels(NashiCore &core);
    QVariantList answerPanel(const Intent &intent) const;
    // L'interface éphémère : ce que chaque réglage montre (controls.h)
    void registerControls(NashiCore &core);
    QVariantList controlParts(const QString &name) const;
    QVariantMap volumePart() const;
    QVariantMap microphonePart() const;
    QVariantMap nightLightPart() const;
    QVariantMap accentPart() const;
    QVariantList bluetoothParts() const;
    QVariantList wifiParts() const;
    QVariantList notificationParts() const;
    QVariantList playerParts() const;
    ActionResult nightLight(const Intent &intent);
    NashiCore *m_core = nullptr;
    // Le dernier échec Bluetooth, montré dans la réponse
    QString m_bluetoothError;

    // Les réponses de la barre « Demande » (Capability::answer)
    QVariantList answerAudio(const Intent &intent) const;
    QVariantList answerDisplay(const Intent &intent) const;
    QVariantList answerTheme(const Intent &intent) const;
    QVariantList answerClock(const Intent &intent) const;
    QVariantList answerNetwork(const Intent &intent) const;
    QVariantList answerMedia(const Intent &intent) const;
    QVariantList answerCapture(const Intent &intent) const;

    ActionResult audio(const Intent &intent);
    ActionResult display(const Intent &intent);
    ActionResult network(const Intent &intent);
    ActionResult bluetooth(const Intent &intent);
    ActionResult theme(const Intent &intent);
    ActionResult media(const Intent &intent);
    ActionResult session(const Intent &intent);
    ActionResult files(const Intent &intent);
    ActionResult apps(const Intent &intent);
    ActionResult capture(const Intent &intent);
    // « ferme tout et garde Netflix », « arrête les processus de Discord »
    struct RunningApp {
        QString id;
        QString name;
        QList<qint64> pids;
        // Les titres de ses fenêtres
        QStringList titles;
    };
    QList<RunningApp> runningApps() const;
    QList<RunningApp> appsToClose(const QString &keep) const;
    ActionResult closeAll(const Intent &intent);
    ActionResult quitProcesses(const Intent &intent);
    ActionResult clock(const Intent &intent);
    ActionResult openApplication(const QString &name);
    ActionResult launch(const QString &desktopId);
    ActionResult findFiles(const QString &query);
    ActionResult surface(QString action, const QString &value);
    // L'hibernation : endormir la fenêtre d'une application (ou
    // « window:<id> »), réveiller une surface par sa clé, et les surfaces
    // endormies dont l'application ou le titre répond à ce nom
    ActionResult hibernateSurface(const QString &target);
    ActionResult wakeSurface(const QString &key);
    QVariantList asleepMatching(const QString &name) const;
    ActionResult spatial(const Intent &intent);
    ActionResult space(const Intent &intent);
    QVariantList answerSpace(const Intent &intent) const;
    QVariantList answerSpatial(const Intent &intent) const;
    ActionResult openFile(const QString &name);
    ActionResult openPath(const QString &path);
    ActionResult openTerminal(const QString &name);
    ActionResult openFolder(const QString &name);
    ActionResult openLocation(const QString &text);
    ActionResult showFolder(const QString &path);
    ActionResult withFolder(const QString &name, const QString &choiceKind,
        ActionResult (SystemCapabilities::*then)(const QString &));
    ActionResult startTerminal(const QString &path);
    ActionResult closeApplication(const QString &name);
    QList<QPair<QString, QString>> windowsByTitle(const QString &name) const;
    ActionResult closeDesktopId(const QString &desktopId);

    Controls m_controls;
};

}
