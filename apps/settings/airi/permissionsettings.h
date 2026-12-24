#pragma once

#include "permissionstore.h"

#include <QObject>
#include <QVariantList>

// Réglages › Permissions : ce que les programmes qui ne sont pas Nashi ont le
// droit de demander à Nashi Core sans reposer la question (« Toujours
// autoriser »). Le même fichier que le bureau, relu à chaque ouverture
class PermissionSettings : public QObject
{
    Q_OBJECT
    // [ { program, name, grants: [ { id, title } ] } ]
    Q_PROPERTY(QVariantList programs READ programs NOTIFY changed)

public:
    explicit PermissionSettings(const QString &path, QObject *parent = nullptr);

    QVariantList programs() const { return m_programs; }

    Q_INVOKABLE void refresh();
    // capability vide : tout ce qu'a reçu ce programme
    Q_INVOKABLE void revoke(const QString &program, const QString &capability = {});

signals:
    void changed();

private:
    Core::PermissionStore m_store;
    QVariantList m_programs;
};
