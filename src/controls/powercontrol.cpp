#include "powercontrol.h"

#include <QDir>
#include <QFile>

PowerControl::PowerControl(QObject *parent)
    : QObject(parent)
{
    updateBatteryAvailability();
}

bool PowerControl::batteryAvailable() const
{
    return m_batteryAvailable;
}

void PowerControl::updateBatteryAvailability()
{
    QDir powerSupply(
        QStringLiteral(
            "/sys/class/power_supply"
        )
    );

    bool available = false;

    const QStringList devices =
        powerSupply.entryList(
            QDir::Dirs
            | QDir::NoDotAndDotDot
        );

    for (const QString &device : devices) {
        QFile typeFile(
            powerSupply.filePath(
                device
                + QStringLiteral("/type")
            )
        );

        if (!typeFile.open(QIODevice::ReadOnly))
            continue;

        const QString type =
            QString::fromUtf8(
                typeFile.readAll()
            ).trimmed();

        if (
            type.compare(
                QStringLiteral("Battery"),
                Qt::CaseInsensitive
            ) == 0
        ) {
            available = true;
            break;
        }
    }

    if (m_batteryAvailable == available)
        return;

    m_batteryAvailable = available;

    emit batteryAvailableChanged();
}