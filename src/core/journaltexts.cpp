// Ce que montre le journal, dans la langue de l'écran : qui, pourquoi, et
// la demande en quelques mots quand la ligne a été écrite dans une autre
// langue. Le fichier garde des identifiants ; le texte d'origine reste
// montré tant que la langue ne change pas (il dit plus : « J'ouvre
// Firefox. » plutôt que « Ouvrir firefox »).
#include "journal.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QHash>
#include <QLocale>

using namespace Qt::StringLiterals;

namespace Core {

namespace {

// Ce que la valeur apporte à la phrase
enum class Value {
    None,   // rien : « Monter le volume »
    Text,   // telle quelle : « Ouvrir %1 »
    Path,   // un chemin : son nom (« Ouvrir rapport.pdf »)
};

struct Template {
    const char *text;
    Value value;
};

const QHash<QString, Template> &templates()
{
    static const QHash<QString, Template> table {
        // Son, écran, réseau
        { u"volume.up"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Monter le volume"), Value::None } },
        { u"volume.down"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Baisser le volume"), Value::None } },
        { u"volume"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Mettre le volume à %1 %"), Value::Text } },
        { u"mute.on"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Couper le son"), Value::None } },
        { u"mute.off"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Remettre le son"), Value::None } },
        { u"mic.on"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Réactiver le micro"), Value::None } },
        { u"mic.off"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Couper le micro"), Value::None } },
        { u"sound.output"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Changer de sortie audio"), Value::None } },
        { u"brightness.up"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Augmenter la luminosité"), Value::None } },
        { u"brightness.down"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Baisser la luminosité"), Value::None } },
        { u"brightness"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Mettre la luminosité à %1 %"), Value::Text } },
        { u"wifi.on"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Activer le Wi-Fi"), Value::None } },
        { u"wifi.off"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Couper le Wi-Fi"), Value::None } },
        { u"wifi.connect"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Se connecter au Wi-Fi « %1 »"), Value::Text } },
        { u"bluetooth.on"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Activer le Bluetooth"), Value::None } },
        { u"bluetooth.off"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Couper le Bluetooth"), Value::None } },
        { u"bluetooth.connect"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Connecter un appareil Bluetooth"), Value::None } },
        { u"bluetooth.disconnect"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Déconnecter un appareil Bluetooth"), Value::None } },
        { u"bluetooth.pair"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Jumeler un appareil Bluetooth"), Value::None } },
        { u"bluetooth.scan"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Chercher des appareils Bluetooth"), Value::None } },
        { u"bluetooth.answer"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Confirmer un code de jumelage"), Value::None } },
        { u"bluetooth.cancel"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Annuler un jumelage"), Value::None } },

        // Apparence, tranquillité
        { u"theme.dark"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Passer au thème sombre"), Value::None } },
        { u"theme.light"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Passer au thème clair"), Value::None } },
        { u"theme.auto"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Thème selon l’heure"), Value::None } },
        { u"accent"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Changer la couleur d’accent"), Value::None } },
        { u"dnd.on"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Activer « Ne pas déranger »"), Value::None } },
        { u"dnd.off"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Arrêter « Ne pas déranger »"), Value::None } },
        { u"nightlight.on"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Activer la veilleuse"), Value::None } },
        { u"nightlight.off"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Arrêter la veilleuse"), Value::None } },
        { u"notifications.banners.on"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Afficher les bannières de notification"), Value::None } },
        { u"notifications.banners.off"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Masquer les bannières de notification"), Value::None } },
        { u"airi.notifications.on"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Laisser Airi dire les notifications"), Value::None } },
        { u"airi.notifications.off"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Ne plus faire dire les notifications à Airi"), Value::None } },
        { u"cinema"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Mode cinéma"), Value::None } },
        { u"subtitles"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Sous-titres"), Value::None } },
        { u"capture"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Faire une capture d’écran"), Value::None } },

        // Session
        { u"session.lock"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Verrouiller la session"), Value::None } },
        { u"session.suspend"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Mettre en veille"), Value::None } },
        { u"session.reboot"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Redémarrer"), Value::None } },
        { u"session.poweroff"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Éteindre"), Value::None } },

        // Lecture
        { u"playpause"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Lecture ou pause"), Value::None } },
        { u"media.play"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Lancer la lecture"), Value::None } },
        { u"media.pause"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Mettre en pause"), Value::None } },
        { u"media.next"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Piste suivante"), Value::None } },
        { u"media.previous"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Piste précédente"), Value::None } },

        // Applications, fichiers
        { u"app.open"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Ouvrir %1"), Value::Text } },
        { u"app.close"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Fermer %1"), Value::Text } },
        { u"app.quit"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Quitter %1"), Value::Text } },
        { u"app.close.id"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Fermer une fenêtre"), Value::None } },
        { u"app.closeall"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Fermer toutes les applications"), Value::None } },
        { u"process.terminate"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Arrêter un programme"), Value::None } },
        { u"terminal.open"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Ouvrir le terminal"), Value::None } },
        { u"terminal.path"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Ouvrir le terminal dans %1"), Value::Path } },
        { u"file.open"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Ouvrir %1"), Value::Path } },
        { u"folder.open"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Ouvrir le dossier %1"), Value::Path } },
        { u"path.open"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Ouvrir %1"), Value::Path } },
        { u"extract"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Extraire %1"), Value::Path } },
        { u"archive.extract"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Extraire %1"), Value::Path } },
        { u"disk.eject"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Éjecter un disque"), Value::None } },
        { u"store.install"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Installer %1"), Value::Text } },
        { u"store.install.id"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Installer un logiciel"), Value::None } },
        { u"store.aur"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Installer un logiciel de l’AUR"), Value::None } },
        { u"store.remove"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Retirer %1"), Value::Text } },
        { u"store.remove.id"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Retirer un logiciel"), Value::None } },
        { u"store.update"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Mettre à jour les logiciels"), Value::None } },
        { u"download"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Télécharger %1"), Value::Text } },
        { u"torrents.pause"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Mettre les téléchargements en pause"), Value::None } },
        { u"torrents.resume"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Reprendre les téléchargements"), Value::None } },
        { u"object.compress"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Compresser %1"), Value::Path } },
        { u"object.send"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Envoyer %1"), Value::Path } },
        { u"object.print"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Imprimer %1"), Value::Path } },
        { u"object.copy"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Copier %1"), Value::Path } },
        { u"object.rename"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Renommer %1"), Value::Path } },
        { u"object.move"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Déplacer %1"), Value::Path } },
        { u"object.reveal"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Montrer %1 dans Lieux"), Value::Path } },
        { u"object.note"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Noter %1"), Value::Path } },
        { u"object.trash"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Mettre %1 à la corbeille"), Value::Path } },
        { u"object.restore"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Restaurer %1"), Value::Path } },

        // Web
        { u"web.open"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Ouvrir %1"), Value::Text } },
        { u"web.search"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Chercher « %1 » sur le web"), Value::Text } },
        { u"web.back"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Revenir à la page précédente"), Value::None } },
        { u"web.forward"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Aller à la page suivante"), Value::None } },
        { u"web.reload"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Recharger la page"), Value::None } },
        { u"web.close"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Fermer la page"), Value::None } },

        // Notes, agenda, rappels, mémoire
        { u"note.add"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Noter « %1 »"), Value::Text } },
        { u"note.remove"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Effacer une note"), Value::None } },
        { u"event.add"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Ajouter « %1 » à l’agenda"), Value::Text } },
        { u"event.remove"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Retirer un rendez-vous"), Value::None } },
        { u"reminder"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Rappel : « %1 »"), Value::Text } },
        { u"reminder.cancel"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Annuler un rappel"), Value::None } },
        { u"memory.keep"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Retenir « %1 »"), Value::Text } },
        { u"memory.forget"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Oublier une période de la mémoire"), Value::None } },
        { u"memory.pause"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Mettre la mémoire en pause"), Value::None } },
        { u"memory.resume"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Reprendre la mémoire"), Value::None } },

        // Activités
        { u"activity.new"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Commencer l’activité « %1 »"), Value::Text } },
        { u"activity.open"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Reprendre l’activité « %1 »"), Value::Text } },
        { u"activity.leave"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Quitter l’activité"), Value::None } },
        { u"activity.rename"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Renommer l’activité en « %1 »"), Value::Text } },
        { u"activity.forget"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Oublier l’activité « %1 »"), Value::Text } },

        // Pages et tableaux
        { u"page.new"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Créer une page"), Value::None } },
        { u"table.new"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Créer un tableau"), Value::None } },
        { u"table.sort"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Trier le tableau"), Value::None } },
        { u"table.column"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Ajouter une colonne au tableau"), Value::None } },
        { u"table.export"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Exporter le tableau"), Value::None } },
        { u"table.undo"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Défaire dans le tableau"), Value::None } },

        // Nashi Spatial
        { u"spatial.on"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Activer Nashi Spatial"), Value::None } },
        { u"spatial.off"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Arrêter Nashi Spatial"), Value::None } },
        { u"spatial.focus"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Mettre une fenêtre au premier plan"), Value::None } },
        { u"spatial.left"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Placer une fenêtre à gauche"), Value::None } },
        { u"spatial.right"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Placer une fenêtre à droite"), Value::None } },
        { u"spatial.larger"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Agrandir une fenêtre"), Value::None } },
        { u"spatial.smaller"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Réduire une fenêtre"), Value::None } },
        { u"spatial.lock"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Fixer une fenêtre"), Value::None } },
        { u"spatial.unlock"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Libérer une fenêtre"), Value::None } },
        { u"spatial.hibernate"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Mettre une fenêtre en hibernation"), Value::None } },
        { u"spatial.dormant"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Endormir une fenêtre"), Value::None } },
        { u"spatial.restore"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Réveiller une fenêtre"), Value::None } },
        { u"spatial.coexist"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Placer deux fenêtres côte à côte"), Value::None } },
        { u"workspace.prepare"_s, { QT_TRANSLATE_NOOP("Core::Journal", "Préparer l’espace de travail"), Value::None } },
    };
    return table;
}

QString translate(const char *text)
{
    return QCoreApplication::translate("Core::Journal", text);
}

}

QString Journal::currentLanguage()
{
    return QLocale::languageToCode(QLocale().language(), QLocale::ISO639Part1);
}

QString Journal::describe(const QString &kind, const QString &value)
{
    const auto found = templates().constFind(kind);
    if (found == templates().cend())
        return {};
    const QString text = translate(found->text);
    switch (found->value) {
    case Value::None:
        return text;
    case Value::Text:
        // Sans la valeur, la phrase ne dit rien ; une référence interne
        // (« @previous ») non plus
        if (value.trimmed().isEmpty() || value.startsWith(u'@'))
            return {};
        return text.arg(value.simplified());
    case Value::Path: {
        // Un chemin : son nom. Un identifiant d'objet n'en est pas un
        if (!value.startsWith(u'/') && !value.startsWith(u'~'))
            return {};
        const QString name = QFileInfo(value).fileName();
        return name.isEmpty() ? QString() : text.arg(name);
    }
    }
    return {};
}

QString Journal::whoText(const Entry &entry)
{
    if (entry.who == Who::Airi)
        return tr("Airi");
    if (entry.who == Who::Core)
        return tr("Core");
    if (entry.who == Who::Program)
        return tr("un programme");
    // Le nom d'un programme, ou un fichier d'avant
    return entry.who;
}

QString Journal::whyText(const Entry &entry)
{
    static const QHash<QString, const char *> reasons {
        { Why::Asked, QT_TR_NOOP("tu l’avais demandé") },
        { Why::Harmless, QT_TR_NOOP("rien de sensible : sans te demander") },
        { Why::AllowedBefore, QT_TR_NOOP("tu l’avais autorisé pour toujours") },
        { Why::AllowedAlways, QT_TR_NOOP("tu l’as autorisé pour toujours") },
        { Why::AllowedOnce, QT_TR_NOOP("tu l’as autorisé") },
        { Why::UnknownCaller, QT_TR_NOOP("je ne sais pas qui la faisait") },
        { Why::NotAllowed, QT_TR_NOOP("tu n’avais rien autorisé") },
    };
    const auto found = reasons.constFind(entry.why);
    return found == reasons.cend() ? entry.why : tr(*found);
}

QString Journal::whatText(const Entry &entry)
{
    // Écrite dans cette langue, ou avant que la langue soit notée
    if (entry.language.isEmpty() || entry.language == currentLanguage())
        return entry.what;
    const QString request = describe(entry.kind, entry.value);
    if (request.isEmpty())
        return entry.what;
    if (!entry.refused)
        return request;
    return entry.subject.isEmpty() ? tr("a refusé une demande d’un programme inconnu : %1").arg(request)
                                   : tr("a refusé à « %1 » : %2").arg(entry.subject, request);
}

}
