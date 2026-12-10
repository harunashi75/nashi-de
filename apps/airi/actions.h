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
};

// Ce qu'Airi sait faire sur le système. Seules les actions écrites ici
// existent : rien de ce qui est tapé n'est exécuté comme une commande.
class Actions
{
public:
    virtual ~Actions() = default;
    virtual ActionResult run(const Intent &intent) = 0;
};
