#include "networkcontrol.h"

#include <QDebug>
#include <QProcessEnvironment>

NetworkControl::NetworkControl(QObject *parent)
    : QObject(parent)
{
    updateStatus();
    startNetworkMonitor();
}

NetworkControl::~NetworkControl()
{
    if (!m_networkMonitor)
        return;

    if (m_networkMonitor->state() == QProcess::NotRunning)
        return;

    m_networkMonitor->terminate();

    if (!m_networkMonitor->waitForFinished(500)) {
        m_networkMonitor->kill();
        m_networkMonitor->waitForFinished(500);
    }
}

QString NetworkControl::networkType() const
{
    return m_networkType;
}

bool NetworkControl::networkAvailable() const
{
    return m_networkAvailable;
}

bool NetworkControl::wifiAvailable() const
{
    return m_wifiAvailable;
}

bool NetworkControl::wifiEnabled() const
{
    return m_wifiEnabled;
}

bool NetworkControl::networkConnected() const
{
    return m_networkConnected;
}

QString NetworkControl::ssid() const
{
    return m_ssid;
}

void NetworkControl::startNetworkMonitor()
{
    if (m_networkMonitor)
        return;

    m_networkMonitor =
        new QProcess(this);

    QProcessEnvironment env =
        QProcessEnvironment::systemEnvironment();

    env.insert(
        QStringLiteral("LC_ALL"),
        QStringLiteral("C")
    );

    m_networkMonitor
        ->setProcessEnvironment(env);

    connect(
        m_networkMonitor,
        &QProcess::readyReadStandardOutput,
        this,
        [this]()
        {
            const QByteArray output =
                m_networkMonitor
                    ->readAllStandardOutput();

            if (output.isEmpty())
                return;

            updateStatus();
        }
    );

    connect(
        m_networkMonitor,
        &QProcess::readyReadStandardError,
        this,
        [this]()
        {
            m_networkMonitor
                ->readAllStandardError();
        }
    );

    m_networkMonitor->start(
        QStringLiteral("nmcli"),
        QStringList()
            << QStringLiteral("monitor")
    );

    if (!m_networkMonitor
            ->waitForStarted(2000))
    {
        qWarning()
            << "Nashi NetworkControl::"
            << "impossible de démarrer"
            << "le moniteur réseau:"
            << m_networkMonitor
                   ->errorString();
    }
}

void NetworkControl::updateStatus()
{
    bool newNetworkAvailable = false;
    bool newWifiAvailable = false;
    bool newWifiEnabled = false;
    bool newNetworkConnected = false;

    QProcessEnvironment env =
        QProcessEnvironment::systemEnvironment();

    env.insert(
        QStringLiteral("LC_ALL"),
        QStringLiteral("C")
    );

    QString newNetworkType =
        QStringLiteral("Disconnected");

    QString newSsid;

    // ========================================
    // NetworkManager disponible ?
    // ========================================

    QProcess generalProc;

    generalProc.setProcessEnvironment(env);

    generalProc.start(
        QStringLiteral("nmcli"),
        QStringList()
            << QStringLiteral("-t")
            << QStringLiteral("-f")
            << QStringLiteral("STATE")
            << QStringLiteral("general")
    );

    if (generalProc.waitForFinished(2000)
        && generalProc.exitStatus()
            == QProcess::NormalExit
        && generalProc.exitCode() == 0)
    {
        newNetworkAvailable = true;
    }

    // ========================================
    // Wi-Fi disponible / activé ?
    // ========================================

    if (newNetworkAvailable) {
        QProcess radioProc;

        radioProc.setProcessEnvironment(env);

        radioProc.start(
            QStringLiteral("nmcli"),
            QStringList()
                << QStringLiteral("-t")
                << QStringLiteral("-f")
                << QStringLiteral("WIFI")
                << QStringLiteral("radio")
        );

        if (radioProc.waitForFinished(2000)
            && radioProc.exitStatus()
                == QProcess::NormalExit
            && radioProc.exitCode() == 0)
        {
            const QString state =
                QString::fromUtf8(
                    radioProc.readAllStandardOutput()
                ).trimmed();

            newWifiEnabled =
                state.compare(
                    QStringLiteral("enabled"),
                    Qt::CaseInsensitive
                ) == 0;
        }

        // ====================================
        // Interfaces réseau
        // ====================================

        QProcess deviceProc;

        deviceProc.setProcessEnvironment(env);

        deviceProc.start(
            QStringLiteral("nmcli"),
            QStringList()
                << QStringLiteral("-t")
                << QStringLiteral("-f")
                << QStringLiteral(
                       "DEVICE,TYPE,STATE,CONNECTION"
                   )
                << QStringLiteral("device")
        );

        if (deviceProc.waitForFinished(2000)
            && deviceProc.exitStatus()
                == QProcess::NormalExit
            && deviceProc.exitCode() == 0)
        {
            const QString output =
                QString::fromUtf8(
                    deviceProc.readAllStandardOutput()
                );

            const QStringList lines =
                output.split(
                    '\n',
                    Qt::SkipEmptyParts
                );

            for (const QString &line : lines) {
                const QStringList parts =
                    line.split(':');

                if (parts.size() < 4)
                    continue;

                const QString type =
                    parts.at(1);

                const QString state =
                    parts.at(2);

                const QString connection =
                    parts.mid(3).join(':');

                if (type == QStringLiteral("wifi")) {
                    newWifiAvailable = true;

                    if (state
                        == QStringLiteral("connected"))
                    {
                        newNetworkConnected = true;
                        newNetworkType =
                            QStringLiteral("Wi-Fi");

                        newSsid = connection;
                    }
                }

                if (type
                        == QStringLiteral("ethernet")
                    && state
                        == QStringLiteral("connected"))
                {
                    newNetworkConnected = true;

                    // Ethernet est prioritaire pour
                    // l'état principal si les deux
                    // existent simultanément.
                    newNetworkType =
                        QStringLiteral("Wired");
                }
            }
        }
    }

    // ========================================
    // Publier seulement les changements
    // ========================================

    if (m_networkAvailable
        != newNetworkAvailable)
    {
        m_networkAvailable =
            newNetworkAvailable;

        emit networkAvailableChanged();
    }

    if (m_wifiAvailable
        != newWifiAvailable)
    {
        m_wifiAvailable =
            newWifiAvailable;

        emit wifiAvailableChanged();
    }

    if (m_wifiEnabled
        != newWifiEnabled)
    {
        m_wifiEnabled =
            newWifiEnabled;

        emit wifiEnabledChanged();
    }

    if (m_networkConnected
        != newNetworkConnected)
    {
        m_networkConnected =
            newNetworkConnected;

        emit networkConnectedChanged();
    }

    if (m_networkType
        != newNetworkType)
    {
        m_networkType =
            newNetworkType;

        emit networkTypeChanged();
    }

    if (m_ssid != newSsid) {
        m_ssid = newSsid;

        emit ssidChanged();
    }
}

void NetworkControl::setWifiEnabled(bool enabled)
{
    // Aucun adaptateur Wi-Fi :
    // Nashi ne tente aucune action.
    if (!m_wifiAvailable)
        return;

    QProcess proc;

    QProcessEnvironment env =
        QProcessEnvironment::systemEnvironment();

    env.insert(
        QStringLiteral("LC_ALL"),
        QStringLiteral("C")
    );

    proc.setProcessEnvironment(env);

    proc.start(
        QStringLiteral("nmcli"),
        QStringList()
            << QStringLiteral("radio")
            << QStringLiteral("wifi")
            << (enabled
                    ? QStringLiteral("on")
                    : QStringLiteral("off"))
    );

    if (!proc.waitForFinished(3000)) {
        qWarning()
            << "Nashi NetworkControl:"
            << "timeout lors du changement Wi-Fi";
        return;
    }

    if (proc.exitStatus() != QProcess::NormalExit
        || proc.exitCode() != 0)
    {
        qWarning()
            << "Nashi NetworkControl:"
            << "impossible de modifier le Wi-Fi:"
            << proc.readAllStandardError();

        return;
    }

    updateStatus();
}

void NetworkControl::toggleWifi()
{
    if (!m_wifiAvailable)
        return;

    setWifiEnabled(!m_wifiEnabled);
}