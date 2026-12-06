#include "updatesettings.h"

#include "settingscommand.h"

#include <KShell>

#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QVariantMap>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace
{
const auto service = u"org.freedesktop.PackageKit"_s;
const auto path = u"/org/freedesktop/PackageKit"_s;
const auto transactionInterface = service + u".Transaction"_s;
const auto propertiesInterface = u"org.freedesktop.DBus.Properties"_s;

// Nashi Terminal : à côté de Réglages une fois installé (même dossier
// bin), ou dans le dossier de build voisin quand Réglages y est lancé
QString nashiTerminal()
{
    const QString here = QCoreApplication::applicationDirPath();
    const QString found = QStandardPaths::findExecutable(u"nashi-terminal"_s, { here, here + u"/../terminal"_s });
    return found.isEmpty() ? QStandardPaths::findExecutable(u"nashi-terminal"_s) : found;
}

QDBusPendingCall call(const QString &object, const QString &interface, const QString &method,
                      const QVariantList &args = {}, int timeout = 5000)
{
    auto message = QDBusMessage::createMethodCall(service, object, interface, method);
    message.setArguments(args);
    message.setInteractiveAuthorizationAllowed(true);
    return QDBusConnection::systemBus().asyncCall(message, timeout);
}
}

UpdateSettings::UpdateSettings(QObject *parent)
    : QObject(parent)
    , m_archCheck(QStandardPaths::findExecutable(u"checkupdates"_s))
    , m_terminal(nashiTerminal())
    , m_pacman(QStandardPaths::findExecutable(u"pacman"_s))
    , m_sudo(QStandardPaths::findExecutable(u"sudo"_s))
    , m_eosUpdate(QStandardPaths::findExecutable(u"eos-update"_s))
{
    m_timeout.setSingleShot(true);
    connect(&m_timeout, &QTimer::timeout, this, [this] {
        if (!m_transaction.isEmpty())
            QDBusConnection::systemBus().send(QDBusMessage::createMethodCall(
                service, m_transaction, transactionInterface, u"Cancel"_s));
        fail(tr("La recherche de mises à jour a expiré."));
    });
    if (m_archCheck.isEmpty()) {
        auto *watcher = new QDBusServiceWatcher(service, QDBusConnection::systemBus(),
                                               QDBusServiceWatcher::WatchForOwnerChange, this);
        connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &oldOwner, const QString &newOwner) {
            if (!oldOwner.isEmpty() && !m_transaction.isEmpty())
                fail(tr("Le service de mises à jour s’est arrêté."));
            if (!newOwner.isEmpty())
                probe();
        });
        probe();
    }
}

void UpdateSettings::probe()
{
    auto *watcher = new QDBusPendingCallWatcher(call(path, propertiesInterface, u"Get"_s,
        {service, u"VersionMajor"_s}), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *call) {
        const QDBusPendingReply<QDBusVariant> reply = *call;
        call->deleteLater();
        m_packageKit = reply.isValid();
        m_version = m_packageKit ? reply.value().variant().toUInt() : 0;
        emit changed();
    });
}

QString UpdateSettings::backend() const
{
    if (!m_archCheck.isEmpty())
        return u"checkupdates"_s;
    return m_packageKit ? u"PackageKit"_s : QString{};
}

bool UpdateSettings::canInstall() const
{
    if (busy() || !m_checked || m_packages.isEmpty())
        return false;
    if (!m_archCheck.isEmpty())
        return !m_terminal.isEmpty() && (!m_eosUpdate.isEmpty() || (!m_sudo.isEmpty() && !m_pacman.isEmpty()));
    return m_packageKit && (m_version == 1 || m_version == 2) &&
        std::any_of(m_packages.cbegin(), m_packages.cend(), [](const QVariant &item) {
            return !item.toMap().value(u"blocked"_s).toBool();
        });
}

void UpdateSettings::check()
{
    if (busy())
        return;

    m_status.clear();
    if (!m_archCheck.isEmpty()) {
        m_operation = ArchCheck;
        emit changed();
        SettingsCommand::run(this, m_archCheck, {u"--nocolor"_s}, [this](SettingsCommand::Result result) {
            if (!result.ok() && (result.code != 2 || !result.output.trimmed().isEmpty())) {
                fail(tr("Impossible de consulter les mises à jour des dépôts."));
                return;
            }
            static const QRegularExpression pattern(u"^(\\S+)\\s+(\\S+)\\s+->\\s+(\\S+)$"_s);
            QVariantList packages;
            for (const auto &line : QString::fromUtf8(result.output).split(u'\n', Qt::SkipEmptyParts)) {
                const auto match = pattern.match(line.trimmed());
                if (match.hasMatch())
                    packages.append(QVariantMap{{u"name"_s, match.captured(1)}, {u"version"_s, match.captured(3)},
                                                 {u"installed"_s, match.captured(2)}});
            }
            if (result.ok() && !result.output.trimmed().isEmpty() && packages.isEmpty()) {
                fail(tr("Le format des mises à jour des dépôts est inconnu."));
                return;
            }
            m_packages = std::move(packages);
            m_operation = Idle;
            m_checked = true;
            emit changed();
        }, 180000);
        return;
    }

    if (!m_packageKit) {
        probe();
        emit failed(tr("Le service PackageKit est indisponible."));
        return;
    }
    startTransaction(Refresh, u"RefreshCache"_s, {false});
}

void UpdateSettings::install()
{
    if (!canInstall())
        return;

    if (!m_archCheck.isEmpty()) {
        // Tapée dans le shell de Nashi Terminal, qui reste ouvert ensuite
        const QStringList command = !m_eosUpdate.isEmpty() ? QStringList{m_eosUpdate}
                                                           : QStringList{m_sudo, m_pacman, u"-Syu"_s};
        if (!QProcess::startDetached(m_terminal, {u"--command"_s, KShell::joinArgs(command)}))
            emit failed(tr("Impossible d’ouvrir le programme de mise à jour dans le terminal."));
        return;
    }

    QStringList ids;
    for (const auto &item : m_packages) {
        const auto update = item.toMap();
        if (!update.value(u"blocked"_s).toBool())
            ids.append(update.value(u"id"_s).toString());
    }
    const qulonglong onlyTrusted = m_version == 2 ? 1ULL << 2 : 1ULL << 1;
    m_status.clear();
    m_restart = 0;
    startTransaction(Install, u"UpdatePackages"_s, {onlyTrusted, ids});
}

void UpdateSettings::startTransaction(Operation operation, const QString &method, const QVariantList &args)
{
    m_operation = operation;
    m_progress = -1;
    m_pendingPackages.clear();
    const auto serial = ++m_serial;
    emit changed();
    if (operation != Install)
        m_timeout.start(180000);

    auto *create = new QDBusPendingCallWatcher(call(path, service, u"CreateTransaction"_s), this);
    connect(create, &QDBusPendingCallWatcher::finished, this,
        [this, serial, method, args](QDBusPendingCallWatcher *watcher) {
        const QDBusPendingReply<QDBusObjectPath> reply = *watcher;
        watcher->deleteLater();
        if (serial != m_serial)
            return;
        if (!reply.isValid()) {
            fail(tr("Impossible de démarrer une opération PackageKit."));
            return;
        }

        m_transaction = reply.value().path();
        auto bus = QDBusConnection::systemBus();
        bus.connect(service, m_transaction, transactionInterface, u"Package"_s,
                    this, SLOT(package(uint,QString,QString)));
        bus.connect(service, m_transaction, transactionInterface, u"Packages"_s,
                    this, SLOT(packagesReceived(QDBusMessage)));
        bus.connect(service, m_transaction, transactionInterface, u"Finished"_s,
                    this, SLOT(packageKitFinished(uint,uint)));
        bus.connect(service, m_transaction, transactionInterface, u"ErrorCode"_s,
                    this, SLOT(packageKitError(uint,QString)));
        bus.connect(service, m_transaction, transactionInterface, u"RequireRestart"_s,
                    this, SLOT(packageKitRestart(uint,QString)));
        bus.connect(service, m_transaction, propertiesInterface, u"PropertiesChanged"_s,
                    this, SLOT(packageKitProgress(QString,QVariantMap)));

        auto *start = new QDBusPendingCallWatcher(call(m_transaction, transactionInterface, method, args, 120000), this);
        connect(start, &QDBusPendingCallWatcher::finished, this,
            [this, serial](QDBusPendingCallWatcher *watcher) {
            const QDBusPendingReply<> reply = *watcher;
            watcher->deleteLater();
            if (serial == m_serial && reply.isError()) {
                qWarning() << reply.error();
                fail(tr("PackageKit n’a pas pu exécuter l’opération."));
            }
        });
    });
}

void UpdateSettings::disconnectTransaction()
{
    m_timeout.stop();
    ++m_serial;
    if (m_transaction.isEmpty())
        return;

    auto bus = QDBusConnection::systemBus();
    bus.disconnect(service, m_transaction, transactionInterface, u"Package"_s,
                   this, SLOT(package(uint,QString,QString)));
    bus.disconnect(service, m_transaction, transactionInterface, u"Packages"_s,
                   this, SLOT(packagesReceived(QDBusMessage)));
    bus.disconnect(service, m_transaction, transactionInterface, u"Finished"_s,
                   this, SLOT(packageKitFinished(uint,uint)));
    bus.disconnect(service, m_transaction, transactionInterface, u"ErrorCode"_s,
                   this, SLOT(packageKitError(uint,QString)));
    bus.disconnect(service, m_transaction, transactionInterface, u"RequireRestart"_s,
                   this, SLOT(packageKitRestart(uint,QString)));
    bus.disconnect(service, m_transaction, propertiesInterface, u"PropertiesChanged"_s,
                   this, SLOT(packageKitProgress(QString,QVariantMap)));
    m_transaction.clear();
}

void UpdateSettings::package(uint info, const QString &id, const QString &summary)
{
    addPackage(info, id, summary, false);
}

void UpdateSettings::packagesReceived(const QDBusMessage &message)
{
    if (m_operation != List || message.path() != m_transaction || message.arguments().isEmpty())
        return;
    const auto data = qvariant_cast<QDBusArgument>(message.arguments().first());
    const auto signature = data.currentSignature();
    if (signature != u"a(uss)" && signature != u"a(uuss)")
        return;

    const bool severity = signature == u"a(uuss)";
    data.beginArray();
    while (!data.atEnd()) {
        uint info = 0;
        uint ignored = 0;
        QString id, summary;
        data.beginStructure();
        data >> info;
        if (severity)
            data >> ignored;
        data >> id >> summary;
        data.endStructure();
        addPackage(info, id, summary, m_version >= 2);
    }
    data.endArray();
}

void UpdateSettings::addPackage(uint info, const QString &id, const QString &summary, bool newApi)
{
    if (m_operation != List)
        return;
    const auto parts = id.split(u';');
    if (parts.size() != 4 || parts[0].isEmpty() || parts[1].isEmpty())
        return;

    const bool blocked = info == (newApi ? 4U : 9U);
    m_pendingPackages.insert(id, {{u"id"_s, id}, {u"name"_s, parts[0]}, {u"version"_s, parts[1]},
                                 {u"summary"_s, summary}, {u"blocked"_s, blocked}, {u"arch"_s, parts[2]}});
}

void UpdateSettings::packageKitFinished(uint exitCode, uint)
{
    constexpr uint success = 1;
    if (exitCode != success) {
        fail(tr("L’opération de mise à jour a échoué."));
        return;
    }

    const auto operation = m_operation;
    disconnectTransaction();
    if (operation == Refresh || operation == Install) {
        if (operation == Install) {
            m_status = m_restart >= 4 ? tr("Installation terminée. Redémarrez l’ordinateur.")
                : m_restart == 3 ? tr("Installation terminée. Rouvrez votre session.")
                : tr("Installation terminée.");
            m_packages.clear();
            m_checked = false;
        }
        startTransaction(List, u"GetUpdates"_s, {qulonglong(1ULL << 1)});
        return;
    }

    m_packages.clear();
    for (const auto &item : std::as_const(m_pendingPackages))
        m_packages.append(item);
    m_checked = true;
    m_operation = Idle;
    emit changed();
}

void UpdateSettings::packageKitError(uint code, const QString &message)
{
    qWarning() << "PackageKit" << code << message;
}

void UpdateSettings::packageKitRestart(uint type, const QString &)
{
    if (m_operation == Install)
        m_restart = qMax(type, m_restart);
}

void UpdateSettings::packageKitProgress(const QString &interface, const QVariantMap &properties)
{
    if (interface == transactionInterface && properties.contains(u"Percentage"_s)) {
        const int value = properties.value(u"Percentage"_s).toInt();
        m_progress = value <= 100 ? value : -1;
        emit changed();
    }
}

void UpdateSettings::fail(const QString &message)
{
    disconnectTransaction();
    m_operation = Idle;
    m_checked = false;
    m_packages.clear();
    emit changed();
    emit failed(message);
}
