#pragma once

#include <QMap>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QDBusMessage;

class UpdateSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString backend READ backend NOTIFY changed)
    Q_PROPERTY(QVariantList packages READ packages NOTIFY changed)
    Q_PROPERTY(bool checked READ checked NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool canInstall READ canInstall NOTIFY changed)
    Q_PROPERTY(bool installing READ installing NOTIFY changed)
    Q_PROPERTY(int progress READ progress NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)

public:
    explicit UpdateSettings(QObject *parent = nullptr);

    QString backend() const;
    QVariantList packages() const { return m_packages; }
    bool checked() const { return m_checked; }
    bool busy() const { return m_operation != Idle; }
    bool canInstall() const;
    bool installing() const { return m_operation == Install; }
    int progress() const { return m_progress; }
    QString status() const { return m_status; }

    Q_INVOKABLE void check();
    Q_INVOKABLE void install();

signals:
    void changed();
    void failed(const QString &message);

private slots:
    void package(uint info, const QString &id, const QString &summary);
    void packagesReceived(const QDBusMessage &message);
    void packageKitFinished(uint exitCode, uint runtime);
    void packageKitError(uint code, const QString &message);
    void packageKitRestart(uint type, const QString &id);
    void packageKitProgress(const QString &interface, const QVariantMap &properties);

private:
    enum Operation { Idle, Refresh, List, Install, ArchCheck };

    void probe();
    void startTransaction(Operation operation, const QString &method, const QVariantList &args);
    void disconnectTransaction();
    void fail(const QString &message);
    void addPackage(uint info, const QString &id, const QString &summary, bool newApi);

    QString m_archCheck;
    QString m_terminal;
    QString m_pacman;
    QString m_sudo;
    QString m_eosUpdate;
    QString m_transaction;
    QString m_status;
    QTimer m_timeout;
    QVariantList m_packages;
    QMap<QString, QVariantMap> m_pendingPackages;
    Operation m_operation = Idle;
    uint m_version = 0;
    uint m_restart = 0;
    int m_progress = -1;
    quint64 m_serial = 0;
    bool m_checked = false;
    bool m_packageKit = false;
};
