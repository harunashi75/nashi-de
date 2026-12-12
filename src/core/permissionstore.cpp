#include "permissionstore.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Core {

PermissionStore::PermissionStore(const QString &path)
    : m_path(path)
{
}

QString PermissionStore::defaultPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u"/Nashi/permissions.json"_s;
}

QVariantList PermissionStore::read() const
{
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(file.readAll()).object().value(u"programs"_s).toArray().toVariantList();
}

bool PermissionStore::write(const QVariantList &programs) const
{
    QDir().mkpath(QFileInfo(m_path).absolutePath());
    QSaveFile file(m_path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    const QJsonObject root { { u"programs"_s, QJsonArray::fromVariantList(programs) } };
    file.write(QJsonDocument(root).toJson());
    return file.commit();
}

bool PermissionStore::allowed(const QString &program, const QString &capability) const
{
    if (program.isEmpty() || capability.isEmpty())
        return false;
    for (const QVariant &entry : read()) {
        const QVariantMap map = entry.toMap();
        if (map.value(u"program"_s).toString() != program)
            continue;
        for (const QVariant &grant : map.value(u"grants"_s).toList()) {
            if (grant.toMap().value(u"id"_s).toString() == capability)
                return true;
        }
    }
    return false;
}

bool PermissionStore::allow(const QString &program, const QString &name, const QString &capability,
                            const QString &title)
{
    if (program.isEmpty() || capability.isEmpty())
        return false;
    QVariantList programs = read();
    const QVariantMap grant { { u"id"_s, capability }, { u"title"_s, title } };
    for (QVariant &entry : programs) {
        QVariantMap map = entry.toMap();
        if (map.value(u"program"_s).toString() != program)
            continue;
        QVariantList grants = map.value(u"grants"_s).toList();
        for (const QVariant &existing : std::as_const(grants)) {
            if (existing.toMap().value(u"id"_s).toString() == capability)
                return true;
        }
        grants.append(grant);
        map.insert(u"grants"_s, grants);
        map.insert(u"name"_s, name);
        entry = map;
        return write(programs);
    }
    programs.append(QVariantMap { { u"program"_s, program }, { u"name"_s, name }, { u"grants"_s, QVariantList { grant } } });
    return write(programs);
}

bool PermissionStore::revoke(const QString &program, const QString &capability)
{
    QVariantList programs = read();
    bool changed = false;
    for (qsizetype at = programs.size() - 1; at >= 0; --at) {
        QVariantMap map = programs.at(at).toMap();
        if (map.value(u"program"_s).toString() != program)
            continue;
        QVariantList grants = map.value(u"grants"_s).toList();
        const qsizetype before = grants.size();
        grants.removeIf([&capability](const QVariant &grant) {
            return capability.isEmpty() || grant.toMap().value(u"id"_s).toString() == capability;
        });
        if (grants.size() == before)
            continue;
        changed = true;
        if (grants.isEmpty()) {
            programs.removeAt(at);
        } else {
            map.insert(u"grants"_s, grants);
            programs[at] = map;
        }
    }
    return !changed || write(programs);
}

QVariantList PermissionStore::programs() const
{
    QVariantList programs = read();
    std::sort(programs.begin(), programs.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(u"name"_s).toString().localeAwareCompare(b.toMap().value(u"name"_s).toString()) < 0;
    });
    return programs;
}

}
