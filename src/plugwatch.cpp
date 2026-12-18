#include "plugwatch.h"

#include <QVariantMap>

using namespace Qt::StringLiterals;

PlugWatch::PlugWatch(QObject *parent)
    : QObject(parent)
{
}

bool PlugWatch::isRemovable(const QVariantMap &drive)
{
    const QString bus = drive.value(u"bus"_s).toString();
    return !drive.value(u"system"_s).toBool() && drive.value(u"mediaAvailable"_s).toBool()
        && drive.value(u"kind"_s).toString() != "loop"_L1
        && (drive.value(u"removable"_s).toBool() || bus == "usb"_L1 || bus == "sdio"_L1);
}

QString PlugWatch::nameOf(const QVariantMap &drive)
{
    const QVariantList volumes = drive.value(u"volumes"_s).toList();
    for (const QVariant &volume : volumes) {
        const QString label = volume.toMap().value(u"label"_s).toString();
        if (!label.isEmpty())
            return label;
    }
    return drive.value(u"name"_s).toString();
}

void PlugWatch::update(const QVariantList &drives)
{
    QHash<QString, QString> now;
    for (const QVariant &entry : drives) {
        const QVariantMap drive = entry.toMap();
        if (isRemovable(drive))
            now.insert(drive.value(u"path"_s).toString(), nameOf(drive));
    }
    if (m_started) {
        for (auto it = now.cbegin(); it != now.cend(); ++it) {
            if (!m_known.contains(it.key()))
                emit plugged(it.value());
        }
        for (auto it = m_known.cbegin(); it != m_known.cend(); ++it) {
            if (!now.contains(it.key()))
                emit unplugged(it.value());
        }
    }
    m_started = true;
    m_known = now;
}
