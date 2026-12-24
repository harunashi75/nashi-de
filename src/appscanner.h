#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QVector>
#include <QDateTime>
#include <QTimer>

struct AppItem
{
    QString name;
    QString exec;
    QString icon;
    QString desktopId;
    QString category;
    int launchCount = 0;
    QDateTime lastUsed;
};

class AppListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum AppRoles
    {
        NameRole = Qt::UserRole + 1,
        ExecRole,
        IconRole,
        DesktopIdRole,
        CategoryRole,
        LaunchCountRole,
        LastUsedRole
    };

    explicit AppListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void loadApplications();
    Q_INVOKABLE void refreshUsage();

    Q_INVOKABLE QVariantList recentApplications() const;

    // Toutes les applications rangées par catégorie, pour le lanceur :
    // [{ "name": "Internet", "apps": [{ "desktopId", "name", "icon" }] }]
    Q_INVOKABLE QVariantList sections() const;

    Q_INVOKABLE QVariantMap appByDesktopId(const QString &desktopId) const;

private:
    QVector<AppItem> m_apps;
    // Une application installée ou retirée : la liste se relit
    QTimer m_reload;
};