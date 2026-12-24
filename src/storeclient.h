#pragma once

#include "storecapabilities.h"

#include <QDBusMessage>
#include <QObject>

#include <functional>

// Le Store (nashi-store, D-Bus org.nashi.Store) vu du bureau : chaque appel
// part sans attendre, et sa réponse arrive par une fonction. Le bureau ne se
// fige jamais, même si le Store démarre, lit son catalogue ou interroge l'AUR.
class StoreClient : public QObject
{
    Q_OBJECT

public:
    explicit StoreClient(QObject *parent = nullptr);

    // La vérification du jour ; ok : les dépôts ont répondu
    void checkUpdates(const std::function<void(bool ok)> &done);
    static void showUpdates();
    // Ce que StoreCapabilities demande ; ce client doit vivre plus longtemps
    StoreCapabilities::Sources sources();

private:
    // « done » reçoit la réponse, ou un message d'erreur passé le délai
    void call(const QString &method, const QVariantList &arguments, int timeout,
              const std::function<void(const QDBusMessage &)> &done, bool start = true);
};
