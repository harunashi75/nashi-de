#include "permissionsettings.h"

PermissionSettings::PermissionSettings(const QString &path, QObject *parent)
    : QObject(parent)
    , m_store(path)
{
    refresh();
}

void PermissionSettings::refresh()
{
    m_programs = m_store.programs();
    emit changed();
}

void PermissionSettings::revoke(const QString &program, const QString &capability)
{
    m_store.revoke(program, capability);
    refresh();
}
