#pragma once

#include "nashicore.h"

#include <QObject>
#include <QVariantList>
#include <QVariantMap>

namespace Core {

// Nashi Core sur D-Bus (org.nashi.Core, /org/nashi/Core), pour Airi, Nashi
// Web et les autres composants de Nashi OS
class CoreService : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.nashi.Core")

public:
    static constexpr auto Name = "org.nashi.Core";
    static constexpr auto Path = "/org/nashi/Core";

    explicit CoreService(NashiCore *core, QObject *parent = nullptr);

    // Publie l'objet et le nom. Faux si le nom est déjà pris
    bool publish();

public slots:
    // Une demande déjà comprise : { message, failed, opened, confirm, choices,
    // choiceKind } — voir NashiCore::request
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

signals:
    Q_SCRIPTABLE void Responded(const QString &kind, bool ok, const QString &message);

private:
    NashiCore *m_core;
};

}
