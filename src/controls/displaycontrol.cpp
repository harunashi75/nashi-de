#include "displaycontrol.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDebug>
#include <QDir>
#include <QFile>

#include <cmath>

namespace
{
constexpr auto BacklightDir = "/sys/class/backlight";

QString readSysfs(const QString &path)
{
    QFile file(path);

    if (!file.open(QIODevice::ReadOnly))
        return {};

    return QString::fromUtf8(file.readAll()).trimmed();
}

// Même priorité que systemd-backlight : l'interface du firmware
// (ACPI) d'abord, puis celle de la plateforme, puis le pilote brut.
int typeRank(const QString &type)
{
    if (type == QLatin1String("firmware"))
        return 0;

    if (type == QLatin1String("platform"))
        return 1;

    if (type == QLatin1String("raw"))
        return 2;

    return 3;
}
}

DisplayControl::DisplayControl(QObject *parent)
    : QObject(parent)
{
    detectBacklight();
}

int DisplayControl::brightness() const
{
    return m_brightness;
}

bool DisplayControl::brightnessAvailable() const
{
    return m_brightnessAvailable;
}

void DisplayControl::detectBacklight()
{
    const QDir dir(QString::fromLatin1(BacklightDir));

    const QStringList devices =
        dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);

    QString best;
    int bestRank = 99;
    int bestMax = 0;

    for (const QString &device : devices) {
        const QString base = dir.filePath(device);

        bool ok = false;
        const int max =
            readSysfs(base + QStringLiteral("/max_brightness")).toInt(&ok);

        if (!ok || max <= 0)
            continue;

        const int rank = typeRank(readSysfs(base + QStringLiteral("/type")));

        if (rank < bestRank) {
            best = device;
            bestRank = rank;
            bestMax = max;
        }
    }

    m_device = best;
    m_maxBrightness = bestMax;

    const bool available = !m_device.isEmpty();

    if (available) {
        const QString base = dir.filePath(m_device);

        // actual_brightness reflète le matériel ; brightness la
        // dernière consigne. On préfère la première.
        bool ok = false;
        int current =
            readSysfs(base + QStringLiteral("/actual_brightness")).toInt(&ok);

        if (!ok)
            current = readSysfs(base + QStringLiteral("/brightness")).toInt(&ok);

        if (ok) {
            const int percent =
                int(std::lround(current * 100.0 / m_maxBrightness));

            if (m_brightness != percent) {
                m_brightness = percent;
                emit brightnessChanged();
            }
        }
    }

    if (m_brightnessAvailable != available) {
        m_brightnessAvailable = available;
        emit brightnessAvailableChanged();
    }
}

void DisplayControl::setBrightness(int level)
{
    if (!m_brightnessAvailable)
        return;

    level = qBound(0, level, 100);

    if (m_brightness != level) {
        m_brightness = level;
        emit brightnessChanged();
    }

    m_pendingLevel = level;

    if (!m_busy)
        sendBrightness();
}

void DisplayControl::sendBrightness()
{
    const int level = m_pendingLevel;

    m_pendingLevel = -1;
    m_busy = true;

    const uint value =
        uint(std::lround(level * double(m_maxBrightness) / 100.0));

    // « auto » : la session de l'appelant. logind autorise sans mot de
    // passe la session active à régler son propre écran.
    QDBusMessage message = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.login1"),
        QStringLiteral("/org/freedesktop/login1/session/auto"),
        QStringLiteral("org.freedesktop.login1.Session"),
        QStringLiteral("SetBrightness")
    );

    message << QStringLiteral("backlight") << m_device << value;

    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::systemBus().asyncCall(message),
        this
    );

    connect(
        watcher,
        &QDBusPendingCallWatcher::finished,
        this,
        [this, watcher]()
        {
            watcher->deleteLater();

            m_busy = false;

            if (watcher->isError()) {
                qWarning()
                    << "Nashi DisplayControl: luminosité refusée:"
                    << watcher->error().message();
            }

            if (m_pendingLevel >= 0)
                sendBrightness();
        }
    );
}
