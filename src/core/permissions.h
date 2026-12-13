#pragma once

#include "caller.h"
#include "nashicore.h"
#include "permissionstore.h"

#include <QList>
#include <QObject>
#include <QTimer>
#include <QVariantMap>

#include <functional>

namespace Core {

// Les permissions des programmes qui ne sont pas Nashi. Une demande sensible
// (éteindre, fermer des applications…) venue d'eux ne part qu'avec l'accord de
// l'utilisateur, donné dans l'interface du bureau (PermissionPrompt.qml) : une
// fois, ou toujours pour ce programme et cette capacité (PermissionStore). Le
// « oui » du programme lui-même ne compte pas.
//
// Les composants de Nashi (Airi) posent eux-mêmes leurs questions : leurs
// demandes passent telles quelles.
class Permissions : public QObject
{
    Q_OBJECT
    // Une question est affichée
    Q_PROPERTY(bool asking READ asking NOTIFY changed)
    // Le programme qui demande : son nom et son chemin
    Q_PROPERTY(QString program READ program NOTIFY changed)
    Q_PROPERTY(QString programPath READ programPath NOTIFY changed)
    // Ce qu'il veut faire (« Éteindre l’ordinateur ? ») et la capacité qu'il
    // recevrait avec « Toujours autoriser »
    Q_PROPERTY(QString action READ action NOTIFY changed)
    Q_PROPERTY(QString capability READ capability NOTIFY changed)
    // D'autres questions attendent derrière celle-ci
    Q_PROPERTY(int waiting READ waiting NOTIFY changed)

public:
    enum Decision { Deny, Once, Always };
    Q_ENUM(Decision)

    using Done = std::function<void(const QVariantMap &)>;

    Permissions(NashiCore *core, PermissionStore *store, QObject *parent = nullptr);

    // Une demande comprise, venue de « caller ». « done » reçoit le résultat
    // (NashiCore::toMap) tout de suite, ou après la réponse de l'utilisateur
    void run(const Caller &caller, const Intent &intent, bool confirmed, const Done &done);

    // La réponse de l'utilisateur à la question affichée. Seulement depuis
    // l'interface du bureau : jamais exporté sur D-Bus
    Q_INVOKABLE void answer(int decision);

    // Sans réponse dans ce délai, c'est non
    void setTimeout(int milliseconds) { m_timeout.setInterval(milliseconds); }

    bool asking() const { return !m_queue.isEmpty(); }
    QString program() const { return asking() ? m_queue.first().caller.name : QString(); }
    QString programPath() const { return asking() ? m_queue.first().caller.program : QString(); }
    QString action() const { return asking() ? m_queue.first().question : QString(); }
    QString capability() const { return asking() ? m_queue.first().title : QString(); }
    int waiting() const { return qMax(0, int(m_queue.size()) - 1); }

    // Le résultat d'un refus
    static QVariantMap refusal(const QString &message);
    ActionResult runAs(const Caller &caller, const QString &why, const Intent &intent, bool confirmed);

signals:
    void changed();

private:
    struct Request {
        Caller caller;
        Intent intent;
        QString capability;
        QString title;
        QString question;
        Done done;
    };

    void show();

    NashiCore *m_core;
    PermissionStore *m_store;
    QList<Request> m_queue;
    QTimer m_timeout;
};

}
