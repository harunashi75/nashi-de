#pragma once

#include <QString>
#include <QVariantList>

namespace Core {

// Les permissions « toujours autoriser » données aux programmes qui ne sont
// pas Nashi, par capacité de Nashi Core. Un fichier JSON relu à chaque
// question, partagé par le bureau (qui les accorde) et Réglages › Permissions
// (qui les retire) :
//
//   { "programs": [ { "program": "/usr/bin/foo", "name": "foo",
//                     "grants": [ { "id": "system.session", "title": "Session" } ] } ] }
class PermissionStore
{
public:
    explicit PermissionStore(const QString &path);

    // ~/.config/Nashi/permissions.json
    static QString defaultPath();

    QString path() const { return m_path; }

    bool allowed(const QString &program, const QString &capability) const;
    bool allow(const QString &program, const QString &name, const QString &capability, const QString &title);
    // Retire une capacité ; capability vide : tout ce qu'a reçu le programme
    bool revoke(const QString &program, const QString &capability = {});
    // [ { program, name, grants: [ { id, title } ] } ], par nom
    QVariantList programs() const;

private:
    QVariantList read() const;
    bool write(const QVariantList &programs) const;

    QString m_path;
};

}
