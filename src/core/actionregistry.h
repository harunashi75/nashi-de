#pragma once

#include <QList>
#include <QString>

// Toutes les demandes que Nashi connaît, une seule fois chacune. Une nouvelle
// action commence ici ; tst_actionregistry échoue si une capacité, une règle,
// un lexique ou la ligne en nomme une qui n'y est pas (faute de frappe, oubli).
//
// Ce qu'il faut confirmer reste dans la capacité (Capability::sensitive) : la
// question à poser y est aussi.
namespace Core::ActionRegistry {

// Ce que la valeur apporte à la phrase du journal
enum class Value {
    None,   // rien : « Monter le volume »
    Text,   // telle quelle : « Ouvrir %1 »
    Path,   // un chemin : son nom (« Ouvrir rapport.pdf »)
};

struct Action {
    QString kind;
    // La demande en quelques mots, pour le journal et les questions de
    // permission (contexte Core::Journal) ; nul : rien à en dire
    const char *text;
    Value value;
    // Un autre programme peut la faire sans accord : visible, réversible d'un
    // geste, et ne rend ni n'envoie rien de privé. Dans le doute, faux
    bool harmless;
};

const QList<Action> &all();
const Action *find(const QString &kind);
// Aussi « <demande>.id » : la même, relancée avec un choix fait dans une liste
bool known(const QString &kind);

}
