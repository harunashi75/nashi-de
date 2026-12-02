#pragma once

#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class NetworkSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QVariantList connections READ connections NOTIFY connectionsChanged)
    Q_PROPERTY(QVariantList vpns READ vpns NOTIFY connectionsChanged)
    Q_PROPERTY(QString selected READ selected NOTIFY detailsChanged)
    Q_PROPERTY(QVariantMap details READ details NOTIFY detailsChanged)
    Q_PROPERTY(bool available READ available NOTIFY connectionsChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit NetworkSettings(QObject *parent = nullptr);

    QVariantList connections() const { return m_connections; }
    QVariantList vpns() const { return m_vpns; }
    QString selected() const { return m_selected; }
    QVariantMap details() const { return m_details; }
    bool available() const { return m_available; }
    bool busy() const { return m_busy; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void select(const QString &uuid);
    Q_INVOKABLE void changeVpn(const QString &uuid, bool connect);
    Q_INVOKABLE void importVpn(const QUrl &file);
    Q_INVOKABLE void saveDns(const QString &uuid, bool auto4, const QString &dns4,
                             bool auto6, const QString &dns6);

signals:
    void connectionsChanged();
    void detailsChanged();
    void busyChanged();
    void failed(const QString &message);
    void notice(const QString &message);

private:
    void readDetails();
    void setBusy(bool busy);
    QVariantMap connection(const QString &uuid) const;

    QVariantList m_connections;
    QVariantList m_vpns;
    QVariantMap m_details;
    QString m_selected;
    quint64 m_detailsRead = 0;
    quint64 m_profileRead = 0;
    bool m_reading = false;
    bool m_available = false;
    bool m_busy = false;
};
