#pragma once

#include "caller.h"
#include "nashicore.h"

#include <QDBusContext>
#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

namespace Core {

class Permissions;

// Nashi Core sur D-Bus (org.nashi.Core, /org/nashi/Core), pour Airi, Nashi
// Web et les autres programmes.
//
// Les composants de Nashi (« trusted » : Airi) posent eux-mêmes leurs
// questions. Pour les autres, une demande passe par Permissions, sauf les
// quelques-unes qui sont sans danger :
// l'utilisateur répond dans le bureau, et la réponse D-Bus attend jusque-là
// (une minute au plus : appeler Run avec un délai assez long). Ask, Answer et
// Resolve, qui touchent à la conversation en cours, leur sont refusés.
class CoreService : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.nashi.Core")

public:
    static constexpr auto Name = "org.nashi.Core";
    static constexpr auto Path = "/org/nashi/Core";

    // « trusted » : les exécutables des composants de Nashi
    CoreService(NashiCore *core, Permissions *permissions, const QStringList &trusted, QObject *parent = nullptr);

    // Publie l'objet et le nom. Faux si le nom est déjà pris
    bool publish();

public slots:
    // Une demande déjà comprise : { message, failed, opened, confirm, choices,
    // choiceKind } ; « denied » : l'utilisateur ne l'a pas permise
    QVariantMap Run(const QString &kind, const QString &value, bool corrected, bool confirmed);
    // « encore » et « mets plutôt 40 » : la demande précédente. { resolved,
    // kind, value } ; resolved est faux si rien ne s'y rapporte
    QVariantMap Resolve(const QString &kind, const QString &value);
    // Une phrase : { understood, reply, awaiting, opened, failed }
    QVariantMap Ask(const QString &text);
    // Oui ou non à la question en attente
    QVariantMap Answer(bool yes);
    // Ce que Nashi sait faire : { id, title, kinds, sensitive }
    QVariantList Capabilities();
    // La langue de Nashi (kit/language.h) : un code, vide pour suivre le
    // système. SetLanguage l'écrit et l'annonce : les applications Nashi
    // se retraduisent sans relancer. Faux pour une langue sans catalogue
    QString Language();
    QStringList Languages();
    bool SetLanguage(const QString &code);

signals:
    // Une demande a été faite. Sans son texte : tout le bus l'entend, et il
    // peut contenir une note ou un souvenir
    Q_SCRIPTABLE void Responded(const QString &kind, bool ok);
    Q_SCRIPTABLE void LanguageChanged(const QString &code);

private:
    // Qui appelle ; un appel venu de l'intérieur du bureau est de confiance
    Caller caller() const;

    NashiCore *m_core;
    Permissions *m_permissions;
    QStringList m_trusted;
};

}
