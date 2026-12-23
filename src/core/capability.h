#pragma once

#include "actions.h"

#include <QString>
#include <QList>
#include <QStringList>
#include <QVariantList>

#include <functional>

namespace Core {

// Une capacité de Nashi : ce que le système sait faire, les demandes
// (« kind » d'IntentEngine) qu'elle traite et ce qu'elle exige avant d'agir.
// Les modules (système, Web…) enregistrent les leurs dans
// NashiCore ; rien d'autre ne s'exécute.
struct Capability {
    QString id;
    QString title;
    // « volume » : exactement cette demande ; « volume. » : toutes celles
    // qui commencent ainsi
    QStringList kinds;
    // Ces demandes ne partent jamais sans un oui
    QStringList sensitive;
    // Celles-ci demandent un oui quand elles ne sont reconnues qu'après la
    // correction d'une faute de frappe
    QStringList sensitiveWhenCorrected;
    // Question posée avant de confirmer ; vide : la question générale
    std::function<QString(const Intent &)> question;
    std::function<ActionResult(const Intent &)> run;
    // À la place de « run », pour ce qui attend un autre programme : rien ne
    // bloque, et « done » reçoit le résultat quand il est là (une seule fois,
    // tout de suite si on veut)
    using Reply = std::function<void(const ActionResult &)>;
    std::function<void(const Intent &, const Reply &done)> runLater;
    // Ce que la ligne écrit en attendant (« Je cherche « krita »… »)
    std::function<QString(const Intent &)> waiting;
    // Les réponses que la barre « Demande » affiche pour cette demande, une
    // ligne chacune : { glyph, title, subtitle, kind, value, ui }. « kind » et
    // « value » : la demande à lancer au choix de la ligne ; « ui » : une
    // action de l'interface (« pulse »). Vide : rien à montrer
    std::function<QVariantList(const Intent &)> answer;
    // Des lignes pour un texte tapé qui n'est pas une demande : en haut de la
    // liste (suggest), ou tout en bas (offer). Même forme que « answer »
    std::function<QVariantList(const QString &)> suggest;
    std::function<QVariantList(const QString &)> offer;
    // Ce qu'il faut aller chercher avant de répondre (recherche de réseaux…)
    std::function<void(const Intent &)> prepare;

    // Interface éphémère (controls.h) : les contrôles que la capacité sait
    // montrer, par nom (« son », « bluetooth »), et pour chacun les demandes
    // qui le font apparaître une fois réussies (« volume. »)
    struct Control {
        QString name;
        QString title;
        QStringList kinds;
    };
    QList<Control> controls;
    // Les parties d'un contrôle, dans l'ordre où les dessiner ; « prepare »
    // reçoit { « control », nom } quand il apparaît
    std::function<QVariantList(const QString &name)> control;
    // « prepare » reçoit aussi les contrôles que la capacité ne déclare pas
    // encore : elle va voir s'ils existent (les contrôles des apps)
    bool prepareAnyControl = false;

    static bool matches(const QString &pattern, const QString &kind)
    {
        return pattern.endsWith(u'.') ? kind.startsWith(pattern) : kind == pattern;
    }

    static bool matchesAny(const QStringList &patterns, const QString &kind)
    {
        for (const QString &pattern : patterns) {
            if (matches(pattern, kind))
                return true;
        }
        return false;
    }

    bool handles(const QString &kind) const { return matchesAny(kinds, kind); }

    bool needsConfirmation(const Intent &intent) const
    {
        return matchesAny(sensitive, intent.kind)
            || (intent.corrected && matchesAny(sensitiveWhenCorrected, intent.kind));
    }
};

}
