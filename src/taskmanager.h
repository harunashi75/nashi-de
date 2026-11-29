#pragma once

#include <QDBusMessage>
#include <QObject>
#include <QString>
#include <QVariantList>

class TaskManager : public QObject
{
    Q_OBJECT

    Q_CLASSINFO(
        "D-Bus Interface",
        "org.nashi.TaskManager"
    )

    Q_PROPERTY(
        QVariantList windows
        READ windows
        NOTIFY windowsChanged
    )

public:
    explicit TaskManager(QObject *parent = nullptr);

    QVariantList windows() const;

    Q_INVOKABLE void updateWindows();
    
    Q_INVOKABLE void toggleWindow(
        const QString &internalId
    );

    Q_INVOKABLE void minimizeWindow(
        const QString &internalId
    );

    Q_INVOKABLE void restoreWindow(
        const QString &internalId
    );

    Q_INVOKABLE void closeWindow(
        const QString &internalId
    );

    Q_INVOKABLE bool isAppRunning(
        const QString &desktopId
    ) const;

    Q_INVOKABLE bool isAppActive(
        const QString &desktopId
    ) const;

    Q_INVOKABLE QString windowForApp(
        const QString &desktopId
    ) const;

    Q_INVOKABLE QVariantList windowsForApp(
        const QString &desktopId
    ) const;

public slots:
    void updateWindowsSnapshot(
        const QString &json
    );

    void sendWindowCommand(
        const QString &action,
        const QString &internalId
    );

    QString takeWindowCommand();

signals:
    void windowsChanged();

private:
    // Appel D-Bus sans attendre la réponse ; l'échec est journalisé.
    void callAsync(
        const QDBusMessage &message,
        const QString &failure
    );

    QVariantList m_windows;

    QString m_pendingWindowCommand;
};