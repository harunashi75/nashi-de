#include "displaycontrol.h"

#include "controls/controllogic.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusVariant>
#include <QDebug>

namespace {
const auto BrightnessService = QStringLiteral("org.kde.ScreenBrightness");
const auto BrightnessPath = QStringLiteral("/org/kde/ScreenBrightness");
}

DisplayControl::DisplayControl(QObject *parent)
    : QObject(parent)
{
    detectBacklight();
}

void DisplayControl::watchBrightnessKeys()
{
    QDBusConnection::sessionBus().connect(BrightnessService, BrightnessPath, BrightnessService,
        QStringLiteral("BrightnessChanged"), this, SLOT(onPowerDevilBrightness(QString,int)));
}

void DisplayControl::onPowerDevilBrightness(const QString &display, int value)
{
    if (display.isEmpty() || display.contains(QLatin1Char('/')))
        return;
    auto message = QDBusMessage::createMethodCall(BrightnessService, BrightnessPath + QLatin1Char('/') + display,
        QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Get"));
    message << QStringLiteral("org.kde.ScreenBrightness.Display") << QStringLiteral("MaxBrightness");
    const auto generation = ++m_indicatorGeneration;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message, 1000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, value, generation] {
        watcher->deleteLater();
        if (watcher->isError() || generation != m_indicatorGeneration)
            return;
        const int maximum = watcher->reply().arguments().value(0).value<QDBusVariant>().variant().toInt();
        if (maximum <= 0)
            return;
        if (!m_busy)
            detectBacklight();
        emit brightnessIndicator(BacklightLogic::toPercent(value, maximum));
    });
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
    const std::optional<BacklightLogic::Backlight> backlight =
        BacklightLogic::detect(QStringLiteral("/sys/class/backlight"));

    m_device = backlight ? backlight->device : QString();
    m_maxBrightness = backlight ? backlight->maxBrightness : 0;

    const bool available = backlight.has_value();

    if (backlight && backlight->percent >= 0 && m_brightness != backlight->percent) {
        m_brightness = backlight->percent;
        emit brightnessChanged();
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

void DisplayControl::stepBrightness(int step)
{
    if (!m_busy)
        detectBacklight();
    if (!m_brightnessAvailable)
        return;
    // Jamais tout noir avec les touches : 1 % reste visible
    const int level = qBound(1, m_brightness + step, 100);
    setBrightness(level);
    emit brightnessIndicator(level);
}

void DisplayControl::sendBrightness()
{
    const int level = m_pendingLevel;

    m_pendingLevel = -1;
    m_busy = true;

    const uint value = BacklightLogic::toRaw(level, m_maxBrightness);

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
