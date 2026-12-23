#pragma once

#include "intentengine.h"

#include <QList>
#include <QString>

struct ActionResult {
    QString message;
    // Plusieurs applications possibles : (identifiant, nom)
    QList<std::pair<QString, QString>> choices = {};
    // Une fenêtre vient d'être ouverte
    bool opened = false;
    bool failed = false;
    // La demande à relancer avec le choix : « app.id », « app.close.id »…
    QString choiceKind = QStringLiteral("app.id");
    // Rien n'a été fait : « message » est la question à poser, et la demande
    // repart avec runConfirmed() si l'utilisateur dit oui
    bool confirm = false;
    // Comment défaire ce qui vient d'être fait (« volume », 30) ; vide si
    // c'est impossible
    QString undoKind;
    QString undoValue;
    // Le travail continue : « message » fait patienter, le vrai résultat
    // arrive plus tard (NashiCore::executeLater, signal « responded »)
    bool later = false;
};

// Ce que Nashi sait faire sur le système (voir Nashi Core). Seules les actions
// enregistrées existent : rien de ce qui est tapé n'est exécuté comme une
// commande.
class Actions
{
public:
    virtual ~Actions() = default;
    virtual ActionResult run(const Intent &intent) = 0;
    // L'utilisateur a déjà dit oui à la question : pas de nouvelle confirmation
    virtual ActionResult runConfirmed(const Intent &intent) { return run(intent); }
    // « encore », « mets plutôt 40 » : la demande précédente, que ce soit la
    // barre ou Airi qui l'ait faite. Faux si cette source n'en garde pas
    virtual bool resolve(Intent *intent) { Q_UNUSED(intent); return false; }
};
