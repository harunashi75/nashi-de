#include "actionregistry.h"

#include <QCoreApplication>
#include <QHash>

using namespace Qt::StringLiterals;

namespace Core::ActionRegistry {

namespace {

// Pour la colonne « harmless » : un mot plutôt qu'un vrai ou faux
constexpr bool Harmless = true;
constexpr bool Asks = false;

}

const QList<Action> &all()
{
    static const QList<Action> table {
        // Son, écran, réseau
        { u"volume.up"_s, QT_TRANSLATE_NOOP("Core::Journal", "Monter le volume"), Value::None, Harmless },
        { u"volume.down"_s, QT_TRANSLATE_NOOP("Core::Journal", "Baisser le volume"), Value::None, Harmless },
        { u"volume"_s, QT_TRANSLATE_NOOP("Core::Journal", "Mettre le volume à %1 %"), Value::Text, Harmless },
        { u"mute.on"_s, QT_TRANSLATE_NOOP("Core::Journal", "Couper le son"), Value::None, Harmless },
        { u"mute.off"_s, QT_TRANSLATE_NOOP("Core::Journal", "Remettre le son"), Value::None, Harmless },
        { u"mic.on"_s, QT_TRANSLATE_NOOP("Core::Journal", "Réactiver le micro"), Value::None, Asks },
        { u"mic.off"_s, QT_TRANSLATE_NOOP("Core::Journal", "Couper le micro"), Value::None, Harmless },
        { u"sound.output"_s, QT_TRANSLATE_NOOP("Core::Journal", "Changer de sortie audio"), Value::None, Asks },
        { u"brightness.up"_s, QT_TRANSLATE_NOOP("Core::Journal", "Augmenter la luminosité"), Value::None, Harmless },
        { u"brightness.down"_s, QT_TRANSLATE_NOOP("Core::Journal", "Baisser la luminosité"), Value::None, Harmless },
        { u"brightness"_s, QT_TRANSLATE_NOOP("Core::Journal", "Mettre la luminosité à %1 %"), Value::Text, Harmless },
        { u"wifi.on"_s, QT_TRANSLATE_NOOP("Core::Journal", "Activer le Wi-Fi"), Value::None, Asks },
        { u"wifi.off"_s, QT_TRANSLATE_NOOP("Core::Journal", "Couper le Wi-Fi"), Value::None, Asks },
        { u"wifi.connect"_s, QT_TRANSLATE_NOOP("Core::Journal", "Se connecter au Wi-Fi « %1 »"), Value::Text, Asks },
        { u"bluetooth.on"_s, QT_TRANSLATE_NOOP("Core::Journal", "Activer le Bluetooth"), Value::None, Asks },
        { u"bluetooth.off"_s, QT_TRANSLATE_NOOP("Core::Journal", "Couper le Bluetooth"), Value::None, Asks },
        { u"bluetooth.connect"_s, QT_TRANSLATE_NOOP("Core::Journal", "Connecter un appareil Bluetooth"), Value::None, Asks },
        { u"bluetooth.disconnect"_s, QT_TRANSLATE_NOOP("Core::Journal", "Déconnecter un appareil Bluetooth"), Value::None, Asks },
        { u"bluetooth.pair"_s, QT_TRANSLATE_NOOP("Core::Journal", "Jumeler un appareil Bluetooth"), Value::None, Asks },
        { u"bluetooth.scan"_s, QT_TRANSLATE_NOOP("Core::Journal", "Chercher des appareils Bluetooth"), Value::None, Asks },
        { u"bluetooth.answer"_s, QT_TRANSLATE_NOOP("Core::Journal", "Confirmer un code de jumelage"), Value::None, Asks },
        { u"bluetooth.cancel"_s, QT_TRANSLATE_NOOP("Core::Journal", "Annuler un jumelage"), Value::None, Asks },

        // Apparence, tranquillité
        { u"theme.dark"_s, QT_TRANSLATE_NOOP("Core::Journal", "Passer au thème sombre"), Value::None, Harmless },
        { u"theme.light"_s, QT_TRANSLATE_NOOP("Core::Journal", "Passer au thème clair"), Value::None, Harmless },
        { u"theme.auto"_s, QT_TRANSLATE_NOOP("Core::Journal", "Thème selon l’heure"), Value::None, Harmless },
        { u"accent"_s, QT_TRANSLATE_NOOP("Core::Journal", "Changer la couleur d’accent"), Value::None, Harmless },
        { u"dnd.on"_s, QT_TRANSLATE_NOOP("Core::Journal", "Activer « Ne pas déranger »"), Value::None, Asks },
        { u"dnd.off"_s, QT_TRANSLATE_NOOP("Core::Journal", "Arrêter « Ne pas déranger »"), Value::None, Asks },
        { u"nightlight.on"_s, QT_TRANSLATE_NOOP("Core::Journal", "Activer la veilleuse"), Value::None, Harmless },
        { u"nightlight.off"_s, QT_TRANSLATE_NOOP("Core::Journal", "Arrêter la veilleuse"), Value::None, Harmless },
        { u"notifications.banners.on"_s, QT_TRANSLATE_NOOP("Core::Journal", "Afficher les bannières de notification"), Value::None, Asks },
        { u"notifications.banners.off"_s, QT_TRANSLATE_NOOP("Core::Journal", "Masquer les bannières de notification"), Value::None, Asks },
        { u"airi.notifications.on"_s, QT_TRANSLATE_NOOP("Core::Journal", "Laisser Airi dire les notifications"), Value::None, Asks },
        { u"airi.notifications.off"_s, QT_TRANSLATE_NOOP("Core::Journal", "Ne plus faire dire les notifications à Airi"), Value::None, Asks },
        { u"cinema"_s, QT_TRANSLATE_NOOP("Core::Journal", "Mode cinéma"), Value::None, Asks },
        { u"subtitles"_s, QT_TRANSLATE_NOOP("Core::Journal", "Sous-titres"), Value::None, Asks },
        { u"capture"_s, QT_TRANSLATE_NOOP("Core::Journal", "Faire une capture d’écran"), Value::None, Asks },

        // Session
        { u"session.lock"_s, QT_TRANSLATE_NOOP("Core::Journal", "Verrouiller la session"), Value::None, Asks },
        { u"session.suspend"_s, QT_TRANSLATE_NOOP("Core::Journal", "Mettre en veille"), Value::None, Asks },
        { u"session.reboot"_s, QT_TRANSLATE_NOOP("Core::Journal", "Redémarrer"), Value::None, Asks },
        { u"session.poweroff"_s, QT_TRANSLATE_NOOP("Core::Journal", "Éteindre"), Value::None, Asks },
        { u"session.hibernate"_s, QT_TRANSLATE_NOOP("Core::Journal", "Mettre en veille prolongée"), Value::None, Asks },
        { u"session.logout"_s, QT_TRANSLATE_NOOP("Core::Journal", "Se déconnecter"), Value::None, Asks },

        // Lecture
        { u"playpause"_s, QT_TRANSLATE_NOOP("Core::Journal", "Lecture ou pause"), Value::None, Harmless },
        { u"media.play"_s, QT_TRANSLATE_NOOP("Core::Journal", "Lancer la lecture"), Value::None, Harmless },
        { u"media.pause"_s, QT_TRANSLATE_NOOP("Core::Journal", "Mettre en pause"), Value::None, Harmless },
        { u"media.next"_s, QT_TRANSLATE_NOOP("Core::Journal", "Piste suivante"), Value::None, Harmless },
        { u"media.previous"_s, QT_TRANSLATE_NOOP("Core::Journal", "Piste précédente"), Value::None, Harmless },

        // Applications, fichiers
        { u"app.open"_s, QT_TRANSLATE_NOOP("Core::Journal", "Ouvrir %1"), Value::Text, Harmless },
        { u"app.close"_s, QT_TRANSLATE_NOOP("Core::Journal", "Fermer %1"), Value::Text, Asks },
        { u"app.quit"_s, QT_TRANSLATE_NOOP("Core::Journal", "Quitter %1"), Value::Text, Asks },
        { u"app.close.id"_s, QT_TRANSLATE_NOOP("Core::Journal", "Fermer une fenêtre"), Value::None, Asks },
        { u"app.closeall"_s, QT_TRANSLATE_NOOP("Core::Journal", "Fermer toutes les applications"), Value::None, Asks },
        { u"process.terminate"_s, QT_TRANSLATE_NOOP("Core::Journal", "Arrêter un programme"), Value::None, Asks },
        { u"terminal.open"_s, QT_TRANSLATE_NOOP("Core::Journal", "Ouvrir le terminal"), Value::None, Asks },
        { u"terminal.path"_s, QT_TRANSLATE_NOOP("Core::Journal", "Ouvrir le terminal dans %1"), Value::Path, Asks },
        { u"file.open"_s, QT_TRANSLATE_NOOP("Core::Journal", "Ouvrir %1"), Value::Path, Asks },
        { u"folder.open"_s, QT_TRANSLATE_NOOP("Core::Journal", "Ouvrir le dossier %1"), Value::Path, Asks },
        { u"path.open"_s, QT_TRANSLATE_NOOP("Core::Journal", "Ouvrir %1"), Value::Path, Asks },
        { u"extract"_s, QT_TRANSLATE_NOOP("Core::Journal", "Extraire %1"), Value::Path, Asks },
        { u"archive.extract"_s, QT_TRANSLATE_NOOP("Core::Journal", "Extraire %1"), Value::Path, Asks },
        { u"disk.eject"_s, QT_TRANSLATE_NOOP("Core::Journal", "Éjecter un disque"), Value::None, Asks },
        { u"store.install"_s, QT_TRANSLATE_NOOP("Core::Journal", "Installer %1"), Value::Text, Asks },
        { u"store.install.id"_s, QT_TRANSLATE_NOOP("Core::Journal", "Installer un logiciel"), Value::None, Asks },
        { u"store.aur"_s, QT_TRANSLATE_NOOP("Core::Journal", "Installer un logiciel de l’AUR"), Value::None, Asks },
        { u"store.remove"_s, QT_TRANSLATE_NOOP("Core::Journal", "Retirer %1"), Value::Text, Asks },
        { u"store.remove.id"_s, QT_TRANSLATE_NOOP("Core::Journal", "Retirer un logiciel"), Value::None, Asks },
        { u"store.update"_s, QT_TRANSLATE_NOOP("Core::Journal", "Mettre à jour les logiciels"), Value::None, Asks },
        { u"download"_s, QT_TRANSLATE_NOOP("Core::Journal", "Télécharger %1"), Value::Text, Asks },
        { u"torrents.pause"_s, QT_TRANSLATE_NOOP("Core::Journal", "Mettre les téléchargements en pause"), Value::None, Asks },
        { u"torrents.resume"_s, QT_TRANSLATE_NOOP("Core::Journal", "Reprendre les téléchargements"), Value::None, Asks },
        { u"object.compress"_s, QT_TRANSLATE_NOOP("Core::Journal", "Compresser %1"), Value::Path, Asks },
        { u"object.send"_s, QT_TRANSLATE_NOOP("Core::Journal", "Envoyer %1"), Value::Path, Asks },
        { u"object.print"_s, QT_TRANSLATE_NOOP("Core::Journal", "Imprimer %1"), Value::Path, Asks },
        { u"object.copy"_s, QT_TRANSLATE_NOOP("Core::Journal", "Copier %1"), Value::Path, Asks },
        { u"object.rename"_s, QT_TRANSLATE_NOOP("Core::Journal", "Renommer %1"), Value::Path, Asks },
        { u"object.move"_s, QT_TRANSLATE_NOOP("Core::Journal", "Déplacer %1"), Value::Path, Asks },
        { u"object.reveal"_s, QT_TRANSLATE_NOOP("Core::Journal", "Montrer %1 dans Lieux"), Value::Path, Asks },
        { u"object.note"_s, QT_TRANSLATE_NOOP("Core::Journal", "Noter %1"), Value::Path, Asks },
        { u"object.trash"_s, QT_TRANSLATE_NOOP("Core::Journal", "Mettre %1 à la corbeille"), Value::Path, Asks },
        { u"object.restore"_s, QT_TRANSLATE_NOOP("Core::Journal", "Restaurer %1"), Value::Path, Asks },

        // Web
        { u"web.open"_s, QT_TRANSLATE_NOOP("Core::Journal", "Ouvrir %1"), Value::Text, Asks },
        { u"web.search"_s, QT_TRANSLATE_NOOP("Core::Journal", "Chercher « %1 » sur le web"), Value::Text, Asks },

        // Notes, agenda, rappels, mémoire
        { u"note.add"_s, QT_TRANSLATE_NOOP("Core::Journal", "Noter « %1 »"), Value::Text, Asks },
        { u"note.remove"_s, QT_TRANSLATE_NOOP("Core::Journal", "Effacer une note"), Value::None, Asks },
        { u"event.add"_s, QT_TRANSLATE_NOOP("Core::Journal", "Ajouter « %1 » à l’agenda"), Value::Text, Asks },
        { u"event.remove"_s, QT_TRANSLATE_NOOP("Core::Journal", "Retirer un rendez-vous"), Value::None, Asks },
        { u"reminder"_s, QT_TRANSLATE_NOOP("Core::Journal", "Rappel : « %1 »"), Value::Text, Asks },
        { u"reminder.cancel"_s, QT_TRANSLATE_NOOP("Core::Journal", "Annuler un rappel"), Value::None, Asks },
        { u"memory.keep"_s, QT_TRANSLATE_NOOP("Core::Journal", "Retenir « %1 »"), Value::Text, Asks },
        { u"memory.forget"_s, QT_TRANSLATE_NOOP("Core::Journal", "Oublier une période de la mémoire"), Value::None, Asks },
        { u"memory.pause"_s, QT_TRANSLATE_NOOP("Core::Journal", "Mettre la mémoire en pause"), Value::None, Asks },
        { u"memory.resume"_s, QT_TRANSLATE_NOOP("Core::Journal", "Reprendre la mémoire"), Value::None, Asks },

        // Activités
        { u"activity.new"_s, QT_TRANSLATE_NOOP("Core::Journal", "Commencer l’activité « %1 »"), Value::Text, Asks },
        { u"activity.open"_s, QT_TRANSLATE_NOOP("Core::Journal", "Reprendre l’activité « %1 »"), Value::Text, Asks },
        { u"activity.leave"_s, QT_TRANSLATE_NOOP("Core::Journal", "Quitter l’activité"), Value::None, Asks },
        { u"activity.rename"_s, QT_TRANSLATE_NOOP("Core::Journal", "Renommer l’activité en « %1 »"), Value::Text, Asks },
        { u"activity.forget"_s, QT_TRANSLATE_NOOP("Core::Journal", "Oublier l’activité « %1 »"), Value::Text, Asks },

        // Pages et tableaux
        { u"page.new"_s, QT_TRANSLATE_NOOP("Core::Journal", "Créer une page"), Value::None, Asks },
        { u"table.new"_s, QT_TRANSLATE_NOOP("Core::Journal", "Créer un tableau"), Value::None, Asks },
        { u"table.sort"_s, QT_TRANSLATE_NOOP("Core::Journal", "Trier le tableau"), Value::None, Asks },
        { u"table.column"_s, QT_TRANSLATE_NOOP("Core::Journal", "Ajouter une colonne au tableau"), Value::None, Asks },
        { u"table.export"_s, QT_TRANSLATE_NOOP("Core::Journal", "Exporter le tableau"), Value::None, Asks },
        { u"table.undo"_s, QT_TRANSLATE_NOOP("Core::Journal", "Défaire dans le tableau"), Value::None, Asks },

        // Nashi Spatial
        { u"spatial.on"_s, QT_TRANSLATE_NOOP("Core::Journal", "Activer Nashi Spatial"), Value::None, Asks },
        { u"spatial.off"_s, QT_TRANSLATE_NOOP("Core::Journal", "Arrêter Nashi Spatial"), Value::None, Asks },
        { u"spatial.focus"_s, QT_TRANSLATE_NOOP("Core::Journal", "Mettre une fenêtre au premier plan"), Value::None, Asks },
        { u"spatial.left"_s, QT_TRANSLATE_NOOP("Core::Journal", "Placer une fenêtre à gauche"), Value::None, Asks },
        { u"spatial.right"_s, QT_TRANSLATE_NOOP("Core::Journal", "Placer une fenêtre à droite"), Value::None, Asks },
        { u"spatial.larger"_s, QT_TRANSLATE_NOOP("Core::Journal", "Agrandir une fenêtre"), Value::None, Asks },
        { u"spatial.smaller"_s, QT_TRANSLATE_NOOP("Core::Journal", "Réduire une fenêtre"), Value::None, Asks },
        { u"spatial.lock"_s, QT_TRANSLATE_NOOP("Core::Journal", "Fixer une fenêtre"), Value::None, Asks },
        { u"spatial.unlock"_s, QT_TRANSLATE_NOOP("Core::Journal", "Libérer une fenêtre"), Value::None, Asks },
        { u"spatial.hibernate"_s, QT_TRANSLATE_NOOP("Core::Journal", "Mettre une fenêtre en hibernation"), Value::None, Asks },
        { u"spatial.dormant"_s, QT_TRANSLATE_NOOP("Core::Journal", "Endormir une fenêtre"), Value::None, Asks },
        { u"spatial.restore"_s, QT_TRANSLATE_NOOP("Core::Journal", "Réveiller une fenêtre"), Value::None, Asks },
        { u"spatial.coexist"_s, QT_TRANSLATE_NOOP("Core::Journal", "Placer deux fenêtres côte à côte"), Value::None, Asks },
        { u"workspace.prepare"_s, QT_TRANSLATE_NOOP("Core::Journal", "Préparer l’espace de travail"), Value::None, Asks },

        // Ce qui se lit ou se montre, sans rien changer
        { u"time"_s, nullptr, Value::None, Harmless },
        { u"calculate"_s, nullptr, Value::None, Harmless },
        { u"undo"_s, nullptr, Value::None, Asks },
        { u"wifi"_s, nullptr, Value::None, Asks },
        { u"control"_s, nullptr, Value::None, Asks },
        { u"system"_s, nullptr, Value::None, Asks },
        { u"disks"_s, nullptr, Value::None, Asks },
        { u"torrents"_s, nullptr, Value::None, Asks },
        { u"agenda"_s, nullptr, Value::None, Asks },
        { u"files.find"_s, nullptr, Value::None, Asks },
        { u"settings.page"_s, nullptr, Value::None, Harmless },
        { u"panel.settings"_s, nullptr, Value::None, Asks },
        { u"panel.sound"_s, nullptr, Value::None, Asks },
        { u"panel.display"_s, nullptr, Value::None, Asks },
        { u"panel.bluetooth"_s, nullptr, Value::None, Asks },
        { u"panel.appearance"_s, nullptr, Value::None, Asks },
        { u"panel.accent"_s, nullptr, Value::None, Asks },
        { u"panel.notifications"_s, nullptr, Value::None, Asks },
        { u"panel.wifi"_s, nullptr, Value::None, Asks },
        { u"note.list"_s, nullptr, Value::None, Asks },
        { u"note.find"_s, nullptr, Value::None, Asks },
        { u"reminder.list"_s, nullptr, Value::None, Asks },
        { u"photos.recent"_s, nullptr, Value::None, Asks },
        { u"pdfpage"_s, nullptr, Value::None, Asks },
        { u"pdfsearch"_s, nullptr, Value::None, Asks },
        { u"journal.show"_s, nullptr, Value::None, Asks },
        { u"memory.when"_s, nullptr, Value::None, Asks },
        { u"memory.find"_s, nullptr, Value::None, Asks },
        { u"activity.list"_s, nullptr, Value::None, Asks },
        { u"object.show"_s, nullptr, Value::None, Asks },
        { u"object.search"_s, nullptr, Value::None, Asks },
        { u"spatial.list"_s, nullptr, Value::None, Asks },
        { u"store.open"_s, nullptr, Value::None, Harmless },
        { u"store.find"_s, nullptr, Value::None, Harmless },
        { u"store.show.id"_s, nullptr, Value::None, Harmless },
        { u"table.filter"_s, nullptr, Value::None, Asks },
        { u"table.count"_s, nullptr, Value::None, Asks },

        // Un choix fait dans une liste : la même demande, avec un identifiant ou un chemin
        { u"app.id"_s, nullptr, Value::None, Asks },
        { u"folder.path"_s, nullptr, Value::None, Asks },
        { u"file.path"_s, nullptr, Value::None, Asks },

        // Airi, et elle seule : la conversation
        { u"again"_s, nullptr, Value::None, Asks },
        { u"again.value"_s, nullptr, Value::None, Asks },
        { u"greet"_s, nullptr, Value::None, Asks },
        { u"thanks"_s, nullptr, Value::None, Asks },
        { u"talk.crisis"_s, nullptr, Value::None, Asks },
        { u"talk.how"_s, nullptr, Value::None, Asks },
        { u"talk.who"_s, nullptr, Value::None, Asks },
        { u"talk.help"_s, nullptr, Value::None, Asks },
        { u"talk.tired"_s, nullptr, Value::None, Asks },
        { u"talk.sad"_s, nullptr, Value::None, Asks },
        { u"talk.happy"_s, nullptr, Value::None, Asks },
        { u"talk.night"_s, nullptr, Value::None, Asks },
        { u"talk.bye"_s, nullptr, Value::None, Asks },
        { u"talk.joke"_s, nullptr, Value::None, Asks },
        { u"talk.compliment"_s, nullptr, Value::None, Asks },
        { u"talk.love"_s, nullptr, Value::None, Asks },
    };
    return table;
}

const Action *find(const QString &kind)
{
    static const QHash<QString, const Action *> index = [] {
        QHash<QString, const Action *> result;
        for (const Action &action : all())
            result.insert(action.kind, &action);
        return result;
    }();
    return index.value(kind);
}

bool known(const QString &kind)
{
    return find(kind) || (kind.endsWith(".id"_L1) && find(kind.chopped(3)));
}

}
