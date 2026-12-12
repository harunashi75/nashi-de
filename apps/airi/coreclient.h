#pragma once

#include "actions.h"

// Les actions d'Airi : elle les confie à Nashi Core (org.nashi.Core), dans le
// bureau, qui les exécute avec les mêmes contrôles et les mêmes confirmations
// que la barre « Demande »
class CoreClient : public Actions
{
public:
    ActionResult run(const Intent &intent) override { return call(intent, false); }
    ActionResult runConfirmed(const Intent &intent) override { return call(intent, true); }

    bool resolve(Intent *intent) override;

private:
    ActionResult call(const Intent &intent, bool confirmed);
};
