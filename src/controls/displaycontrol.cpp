#include "displaycontrol.h"

#include <QProcess>

DisplayControl::DisplayControl(QObject *parent)
    : QObject(parent)
{
    updateBrightnessAvailability();
}

int DisplayControl::brightness() const
{
    return m_brightness;
}

void DisplayControl::setBrightness(int level)
{
    if (m_brightness == level)
        return;

    m_brightness = level;

    QProcess::startDetached(
        QStringLiteral("brightnessctl"),
        QStringList()
            << QStringLiteral("set")
            << QStringLiteral("%1%").arg(level)
    );

    emit brightnessChanged();
}

bool DisplayControl::brightnessAvailable() const
{
    return m_brightnessAvailable;
}

void DisplayControl::updateBrightnessAvailability()
{
    QProcess proc;

    proc.start(
        QStringLiteral("brightnessctl"),
        QStringList()
            << QStringLiteral("-l")
    );

    bool available = false;

    if (
        proc.waitForFinished(2000)
        && proc.exitStatus() == QProcess::NormalExit
        && proc.exitCode() == 0
    ) {
        const QString output =
            QString::fromUtf8(
                proc.readAllStandardOutput()
            ).trimmed();

        available = !output.isEmpty();
    }

    if (m_brightnessAvailable == available)
        return;

    m_brightnessAvailable = available;

    emit brightnessAvailableChanged();
}