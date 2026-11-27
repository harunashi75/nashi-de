#pragma once

#include <QObject>
#include <QString>
#include <QDateTime>

class AppLauncher : public QObject
{
    Q_OBJECT

public:
    explicit AppLauncher(QObject *parent = nullptr);

    Q_INVOKABLE void launch(const QString &desktopId);

    // Affiche / masque l'effet « Overview » de KWin (vue des espaces).
    Q_INVOKABLE void toggleOverview();

    Q_INVOKABLE int launchCount(
        const QString &desktopId
    ) const;

    Q_INVOKABLE QDateTime lastUsed(
        const QString &desktopId
    ) const;

signals:
    void applicationLaunched(const QString &desktopId);

private:
    void recordLaunch(const QString &desktopId);
};