#include "linewords.h"

#include <QHash>
#include <QRegularExpression>
#include <QVariantMap>

#include <algorithm>

using namespace Qt::StringLiterals;

QString LineWords::simplify(const QString &text)
{
    QString result = text.toLower().normalized(QString::NormalizationForm_D);
    result.removeIf([](QChar c) { return c.unicode() >= 0x300 && c.unicode() <= 0x36f; });
    return result;
}

QString LineWords::listFor(const QString &text)
{
    static const QRegularExpression apps(u"^(apps|applications|toutes les apps|tout|menu|lanceur|launcher|all apps)$"_s);
    static const QRegularExpression tray(u"^(arriere[- ]?plan|en arriere[- ]?plan|tray|background|zone de notification)$"_s);
    static const QRegularExpression clipboard(u"^(presse[- ]?papiers?|clipboard|copies?|copie)$"_s);
    const QString typed = simplify(text.trimmed());
    if (typed.isEmpty())
        return {};
    if (apps.match(typed).hasMatch())
        return u"apps"_s;
    if (tray.match(typed).hasMatch())
        return u"tray"_s;
    if (clipboard.match(typed).hasMatch())
        return u"clipboard"_s;
    return {};
}

QVariantList LineWords::matchActions(const QString &text, const QVariantList &actions)
{
    static const QRegularExpression spaces(u"\\s+"_s);
    static const QRegularExpression separators(u"[\\s’'-]+"_s);
    const QStringList words = simplify(text).split(spaces, Qt::SkipEmptyParts);
    if (words.isEmpty() || (words.size() == 1 && words.first().size() < 2))
        return {};

    QVariantList found;
    for (const QVariant &value : actions) {
        const QVariantMap action = value.toMap();
        if (!action.value(u"available"_s).toBool())
            continue;
        const QStringList haystack = simplify(action.value(u"title"_s).toString() + u' '
                                              + action.value(u"keywords"_s).toString())
                                         .split(separators, Qt::SkipEmptyParts);
        const bool all = std::all_of(words.cbegin(), words.cend(), [&haystack](const QString &word) {
            return std::any_of(haystack.cbegin(), haystack.cend(),
                               [&word](const QString &candidate) { return candidate.startsWith(word); });
        });
        if (all && found.size() < 5)
            found.append(action);
    }
    return found;
}

QString LineWords::describe(const QString &kind, const QString &value)
{
    // Le nom d'un tableau ou d'une page neufs est facultatif
    if (kind == "table.new"_L1)
        return value.isEmpty() ? tr("Nouveau tableau") : tr("Nouveau tableau « %1 »").arg(value);
    if (kind == "page.new"_L1)
        return value.isEmpty() ? tr("Nouvelle page") : tr("Nouvelle page « %1 »").arg(value);
    // Avec la valeur de la demande
    static const QHash<QString, const char *> titled {
        { u"app.open"_s, QT_TR_NOOP("Ouvrir %1") },
        { u"app.close"_s, QT_TR_NOOP("Fermer %1") },
        { u"file.open"_s, QT_TR_NOOP("Ouvrir le fichier %1") },
        { u"files.find"_s, QT_TR_NOOP("Chercher « %1 »") },
        { u"terminal.open"_s, QT_TR_NOOP("Ouvrir %1 dans le terminal") },
        { u"app.quit"_s, QT_TR_NOOP("Arrêter les processus de %1") },
        { u"web.open"_s, QT_TR_NOOP("Ouvrir %1") },
        { u"note.add"_s, QT_TR_NOOP("Créer la note « %1 »") },
        { u"event.add"_s, QT_TR_NOOP("Ajouter le rendez-vous « %1 »") },
        { u"web.search"_s, QT_TR_NOOP("Chercher « %1 » sur le web") },
        { u"volume"_s, QT_TR_NOOP("Volume à %1 %") },
        { u"brightness"_s, QT_TR_NOOP("Luminosité à %1 %") },
        { u"spatial.focus"_s, QT_TR_NOOP("Agrandir %1") },
        { u"spatial.dormant"_s, QT_TR_NOOP("Réduire %1") },
        { u"spatial.restore"_s, QT_TR_NOOP("Ramener %1") },
        { u"spatial.larger"_s, QT_TR_NOOP("Donner plus de place à %1") },
        { u"spatial.smaller"_s, QT_TR_NOOP("Donner moins de place à %1") },
        { u"spatial.left"_s, QT_TR_NOOP("%1 à gauche") },
        { u"spatial.right"_s, QT_TR_NOOP("%1 à droite") },
        { u"spatial.hibernate"_s, QT_TR_NOOP("Mettre %1 en hibernation") },
    };
    // Sans valeur
    static const QHash<QString, const char *> fixed {
        { u"folder.open"_s, QT_TR_NOOP("Ouvrir le dossier") },
        { u"media.pause"_s, QT_TR_NOOP("Mettre en pause") },
        { u"media.play"_s, QT_TR_NOOP("Reprendre la lecture") },
        { u"volume.up"_s, QT_TR_NOOP("Monter le volume") },
        { u"volume.down"_s, QT_TR_NOOP("Baisser le volume") },
        { u"mute.on"_s, QT_TR_NOOP("Couper le son") },
        { u"mute.off"_s, QT_TR_NOOP("Remettre le son") },
        { u"brightness.up"_s, QT_TR_NOOP("Augmenter la luminosité") },
        { u"brightness.down"_s, QT_TR_NOOP("Baisser la luminosité") },
        { u"wifi.on"_s, QT_TR_NOOP("Activer le Wi-Fi") },
        { u"wifi.off"_s, QT_TR_NOOP("Désactiver le Wi-Fi") },
        { u"bluetooth.on"_s, QT_TR_NOOP("Activer le Bluetooth") },
        { u"bluetooth.off"_s, QT_TR_NOOP("Désactiver le Bluetooth") },
        { u"theme.dark"_s, QT_TR_NOOP("Passer en mode sombre") },
        { u"theme.light"_s, QT_TR_NOOP("Passer en mode clair") },
        { u"dnd.on"_s, QT_TR_NOOP("Activer le mode calme") },
        { u"dnd.off"_s, QT_TR_NOOP("Désactiver le mode calme") },
        { u"session.lock"_s, QT_TR_NOOP("Verrouiller l’écran") },
        { u"session.suspend"_s, QT_TR_NOOP("Mettre en veille") },
        { u"session.reboot"_s, QT_TR_NOOP("Redémarrer") },
        { u"session.poweroff"_s, QT_TR_NOOP("Éteindre") },
        { u"workspace.prepare"_s, QT_TR_NOOP("Préparer mon espace de travail") },
        { u"reminder"_s, QT_TR_NOOP("Créer un rappel") },
        { u"reminder.list"_s, QT_TR_NOOP("Voir mes rappels") },
        { u"reminder.cancel"_s, QT_TR_NOOP("Annuler le rappel") },
        { u"disk.eject"_s, QT_TR_NOOP("Éjecter la clé") },
        { u"torrents.pause"_s, QT_TR_NOOP("Mettre les téléchargements en pause") },
        { u"torrents.resume"_s, QT_TR_NOOP("Reprendre les téléchargements") },
        { u"store.update"_s, QT_TR_NOOP("Mettre à jour les logiciels") },
        { u"app.closeall"_s, QT_TR_NOOP("Tout fermer") },
        { u"web.back"_s, QT_TR_NOOP("Page précédente") },
        { u"web.forward"_s, QT_TR_NOOP("Page suivante") },
        { u"web.reload"_s, QT_TR_NOOP("Actualiser la page") },
        { u"web.close"_s, QT_TR_NOOP("Fermer la page") },
        { u"spatial.on"_s, QT_TR_NOOP("Activer Nashi Spatial") },
        { u"spatial.off"_s, QT_TR_NOOP("Désactiver Nashi Spatial") },
        { u"spatial.coexist"_s, QT_TR_NOOP("Afficher les applications ensemble") },
        { u"spatial.lock"_s, QT_TR_NOOP("Verrouiller la disposition") },
        { u"spatial.unlock"_s, QT_TR_NOOP("Déverrouiller la disposition") },
    };
    if (const auto it = titled.constFind(kind); it != titled.cend())
        return tr(*it).arg(value);
    if (const auto it = fixed.constFind(kind); it != fixed.cend())
        return tr(*it);
    return {};
}
