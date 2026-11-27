#include "bluetoothcontrol.h"

#include <QDebug>
#include <QProcessEnvironment>
#include <QRegularExpression>

BluetoothControl::BluetoothControl(QObject *parent)
    : QObject(parent)
{
    updateBluetoothStatus();
    updateBluetoothDevices();
    startBluetoothMonitor();
}

BluetoothControl::~BluetoothControl()
{
    if (!m_bluetoothMonitor)
        return;

    if (m_bluetoothMonitor->state() == QProcess::NotRunning)
        return;

    m_bluetoothMonitor->terminate();

    if (!m_bluetoothMonitor->waitForFinished(500)) {
        m_bluetoothMonitor->kill();
        m_bluetoothMonitor->waitForFinished(500);
    }
}

bool BluetoothControl::bluetoothAvailable() const
{
    return m_bluetoothAvailable;
}

bool BluetoothControl::bluetoothEnabled() const
{
    return m_bluetoothEnabled;
}

QString BluetoothControl::bluetoothControllerName() const
{
    return m_bluetoothControllerName;
}

void BluetoothControl::updateBluetoothStatus()
{
    QProcess proc;

    QProcessEnvironment env =
        QProcessEnvironment::systemEnvironment();

    env.insert(
        QStringLiteral("LC_ALL"),
        QStringLiteral("C")
    );

    proc.setProcessEnvironment(env);

    proc.start(
        QStringLiteral("bluetoothctl"),
        QStringList() << QStringLiteral("show")
    );

    bool available = false;
    bool enabled = false;
    QString controllerName;

    if (
        proc.waitForFinished(3000)
        && proc.exitStatus() == QProcess::NormalExit
        && proc.exitCode() == 0
    ) {
        const QString output =
            QString::fromUtf8(
                proc.readAllStandardOutput()
            );

        // bluetoothctl show réussit seulement si un
        // contrôleur BlueZ utilisable est disponible.
        available = true;

        const QStringList lines =
            output.split('\n');

        for (const QString &rawLine : lines) {
            const QString line =
                rawLine.trimmed();

            if (line.startsWith(
                    QStringLiteral("Powered:")))
            {
                enabled =
                    line.section(':', 1)
                        .trimmed()
                        .compare(
                            QStringLiteral("yes"),
                            Qt::CaseInsensitive
                        ) == 0;
            }

            if (line.startsWith(
                    QStringLiteral("Alias:")))
            {
                controllerName =
                    line.section(':', 1)
                        .trimmed();
            }
        }
    }

    if (m_bluetoothAvailable != available) {
        m_bluetoothAvailable = available;
        emit bluetoothAvailableChanged();
    }

    if (m_bluetoothEnabled != enabled) {
        m_bluetoothEnabled = enabled;
        emit bluetoothEnabledChanged();
    }

    if (
        m_bluetoothControllerName
        != controllerName
    ) {
        m_bluetoothControllerName =
            controllerName;

        emit bluetoothControllerNameChanged();
    }
}

void BluetoothControl::startBluetoothMonitor()
{
    if (m_bluetoothMonitor)
        return;

    m_bluetoothMonitor =
        new QProcess(this);

    QProcessEnvironment env =
        QProcessEnvironment::systemEnvironment();

    env.insert(
        QStringLiteral("LC_ALL"),
        QStringLiteral("C")
    );

    m_bluetoothMonitor
        ->setProcessEnvironment(env);

    connect(
        m_bluetoothMonitor,
        &QProcess::readyReadStandardOutput,
        this,
        [this]()
        {
            const QByteArray output =
                m_bluetoothMonitor
                    ->readAllStandardOutput();

            if (output.isEmpty())
                return;

            updateBluetoothStatus();
            updateBluetoothDevices();
        }
    );

    connect(
        m_bluetoothMonitor,
        &QProcess::readyReadStandardError,
        this,
        [this]()
        {
            m_bluetoothMonitor
                ->readAllStandardError();
        }
    );

    m_bluetoothMonitor->start(
        QStringLiteral("bluetoothctl"),
        QStringList()
            << QStringLiteral("--monitor")
    );

    if (!m_bluetoothMonitor
            ->waitForStarted(2000))
    {
        qWarning()
            << "Nashi BluetoothControl:"
            << "impossible de démarrer"
            << "le moniteur Bluetooth:"
            << m_bluetoothMonitor
                   ->errorString();
    }
}

void BluetoothControl::setBluetoothEnabled(bool enabled)
{
    if (!m_bluetoothAvailable)
        return;

    // Rien à faire si on est déjà dans l'état demandé.
    if (m_bluetoothEnabled == enabled)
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
        QStringLiteral("bluetoothctl"),
        QStringList()
            << QStringLiteral("power")
            << (enabled
                    ? QStringLiteral("on")
                    : QStringLiteral("off"))
    );

    if (!proc.waitForFinished(5000)) {
        qWarning()
            << "Nashi BluetoothControl:"
            << "timeout lors du changement Bluetooth";
        return;
    }

    if (
        proc.exitStatus() != QProcess::NormalExit
        || proc.exitCode() != 0
    ) {
        qWarning()
            << "Nashi BluetoothControl:"
            << "impossible de modifier le Bluetooth:"
            << proc.readAllStandardError();

        return;
    }

    // On relit toujours BlueZ au lieu de supposer
    // que la commande a réussi.
    updateBluetoothStatus();
}

void BluetoothControl::toggleBluetooth()
{
    if (!m_bluetoothAvailable)
        return;

    setBluetoothEnabled(
        !m_bluetoothEnabled
    );
}

QVariantList BluetoothControl::bluetoothDevices() const
{
    return m_bluetoothDevices;
}

void BluetoothControl::updateBluetoothDevices()
{
    QVariantList devices;

    if (!m_bluetoothAvailable) {
        if (m_bluetoothDevices != devices) {
            m_bluetoothDevices = devices;
            emit bluetoothDevicesChanged();
        }

        return;
    }

    QProcess listProc;

    QProcessEnvironment env =
        QProcessEnvironment::systemEnvironment();

    env.insert(
        QStringLiteral("LC_ALL"),
        QStringLiteral("C")
    );

    listProc.setProcessEnvironment(env);

    listProc.start(
        QStringLiteral("bluetoothctl"),
        QStringList() << QStringLiteral("devices")
    );

    if (
        !listProc.waitForFinished(3000)
        || listProc.exitStatus() != QProcess::NormalExit
        || listProc.exitCode() != 0
    ) {
        return;
    }

    const QString output =
        QString::fromUtf8(
            listProc.readAllStandardOutput()
        );

    const QStringList lines =
        output.split(
            '\n',
            Qt::SkipEmptyParts
        );

    for (const QString &rawLine : lines) {
        const QString line =
            rawLine.trimmed();

        if (!line.startsWith(QStringLiteral("Device ")))
            continue;

        const QString content =
            line.mid(7);

        const int firstSpace =
            content.indexOf(' ');

        if (firstSpace <= 0)
            continue;

        const QString address =
            content.left(firstSpace).trimmed();

        QString name =
            content.mid(firstSpace + 1).trimmed();

        // --------------------------------------------
        // Informations détaillées
        // --------------------------------------------

        QProcess infoProc;
        infoProc.setProcessEnvironment(env);

        infoProc.start(
            QStringLiteral("bluetoothctl"),
            QStringList()
                << QStringLiteral("info")
                << address
        );

        bool paired = false;
        bool trusted = false;
        bool connected = false;
        int battery = -1;
        QString icon;

        if (
            infoProc.waitForFinished(3000)
            && infoProc.exitStatus() == QProcess::NormalExit
            && infoProc.exitCode() == 0
        ) {
            const QString info =
                QString::fromUtf8(
                    infoProc.readAllStandardOutput()
                );

            const QStringList infoLines =
                info.split('\n');

            for (const QString &rawInfoLine : infoLines) {
                const QString infoLine =
                    rawInfoLine.trimmed();

                if (infoLine.startsWith(QStringLiteral("Alias:"))) {
                    const QString alias =
                        infoLine.section(':', 1).trimmed();

                    if (!alias.isEmpty())
                        name = alias;
                }

                else if (infoLine.startsWith(QStringLiteral("Icon:"))) {
                    icon =
                        infoLine.section(':', 1).trimmed();
                }

                else if (infoLine.startsWith(QStringLiteral("Paired:"))) {
                    paired =
                        infoLine.section(':', 1)
                            .trimmed()
                            .compare(
                                QStringLiteral("yes"),
                                Qt::CaseInsensitive
                            ) == 0;
                }

                else if (infoLine.startsWith(QStringLiteral("Trusted:"))) {
                    trusted =
                        infoLine.section(':', 1)
                            .trimmed()
                            .compare(
                                QStringLiteral("yes"),
                                Qt::CaseInsensitive
                            ) == 0;
                }

                else if (infoLine.startsWith(QStringLiteral("Connected:"))) {
                    connected =
                        infoLine.section(':', 1)
                            .trimmed()
                            .compare(
                                QStringLiteral("yes"),
                                Qt::CaseInsensitive
                            ) == 0;
                }

                else if (
                    infoLine.startsWith(
                        QStringLiteral("Battery Percentage:")
                    )
                ) {
                    QRegularExpression re(
                        QStringLiteral("\\((\\d+)\\)")
                    );

                    const QRegularExpressionMatch match =
                        re.match(infoLine);

                    if (match.hasMatch())
                        battery =
                            match.captured(1).toInt();
                }
            }
        }

        QVariantMap device;

        device.insert(
            QStringLiteral("address"),
            address
        );

        device.insert(
            QStringLiteral("name"),
            name
        );

        device.insert(
            QStringLiteral("icon"),
            icon
        );

        device.insert(
            QStringLiteral("paired"),
            paired
        );

        device.insert(
            QStringLiteral("trusted"),
            trusted
        );

        device.insert(
            QStringLiteral("connected"),
            connected
        );

        device.insert(
            QStringLiteral("battery"),
            battery
        );

        devices.append(device);
    }

    if (m_bluetoothDevices == devices)
        return;

    m_bluetoothDevices = devices;
    emit bluetoothDevicesChanged();
}

void BluetoothControl::connectBluetoothDevice(const QString &address)
{
    if (!m_bluetoothAvailable || !m_bluetoothEnabled)
        return;

    if (address.trimmed().isEmpty())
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
        QStringLiteral("bluetoothctl"),
        QStringList()
            << QStringLiteral("connect")
            << address
    );

    if (!proc.waitForFinished(10000)) {
        proc.kill();
        proc.waitForFinished();

        qWarning()
            << "Nashi Bluetooth:"
            << "connection timeout:"
            << address;

        return;
    }

    if (
        proc.exitStatus() != QProcess::NormalExit
        || proc.exitCode() != 0
    ) {
        qWarning()
            << "Nashi Bluetooth:"
            << "unable to connect:"
            << address
            << proc.readAllStandardError();

        return;
    }

    updateBluetoothDevices();
}


void BluetoothControl::disconnectBluetoothDevice(const QString &address)
{
    if (!m_bluetoothAvailable)
        return;

    if (address.trimmed().isEmpty())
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
        QStringLiteral("bluetoothctl"),
        QStringList()
            << QStringLiteral("disconnect")
            << address
    );

    if (!proc.waitForFinished(10000)) {
        proc.kill();
        proc.waitForFinished();

        qWarning()
            << "Nashi Bluetooth:"
            << "disconnection timeout:"
            << address;

        return;
    }

    if (
        proc.exitStatus() != QProcess::NormalExit
        || proc.exitCode() != 0
    ) {
        qWarning()
            << "Nashi Bluetooth:"
            << "unable to disconnect:"
            << address
            << proc.readAllStandardError();

        return;
    }

    updateBluetoothDevices();
}