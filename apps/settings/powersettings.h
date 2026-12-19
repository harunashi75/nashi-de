#pragma once

#include <QObject>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class PowerSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString editedProfile READ editedProfile NOTIFY policyChanged)
    Q_PROPERTY(QString activeProfile READ activeProfile NOTIFY serviceChanged)
    Q_PROPERTY(QVariantMap policy READ policy NOTIFY policyChanged)
    Q_PROPERTY(bool available READ available NOTIFY serviceChanged)
    // Sans PowerDevil (installation légère) : le bureau Nashi applique ces
    // réglages, et les modes viennent de power-profiles-daemon
    Q_PROPERTY(bool managedByNashi READ managedByNashi CONSTANT)
    Q_PROPERTY(bool lidPresent READ lidPresent NOTIFY serviceChanged)
    Q_PROPERTY(bool canHibernate READ canHibernate NOTIFY serviceChanged)
    Q_PROPERTY(QStringList performanceChoices READ performanceChoices NOTIFY performanceChanged)
    Q_PROPERTY(QString activePerformance READ activePerformance NOTIFY performanceChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit PowerSettings(QObject *parent = nullptr);

    QString editedProfile() const { return m_editedProfile; }
    QString activeProfile() const { return m_activeProfile; }
    QVariantMap policy() const { return m_policy; }
    bool available() const { return m_available; }
    bool managedByNashi() const { return m_managedByNashi; }
    bool lidPresent() const { return m_lidPresent; }
    bool canHibernate() const { return m_canHibernate; }
    QStringList performanceChoices() const { return m_performanceChoices; }
    QString activePerformance() const { return m_activePerformance; }
    bool busy() const { return m_busy; }

    Q_INVOKABLE void editProfile(const QString &profile);
    Q_INVOKABLE void setDelay(const QString &setting, int seconds);
    Q_INVOKABLE void setAction(const QString &setting, int action);
    Q_INVOKABLE void setInhibitLid(bool inhibit);
    Q_INVOKABLE void setConfiguredPerformance(const QString &profile);
    Q_INVOKABLE void setActivePerformance(const QString &profile);

signals:
    void policyChanged();
    void serviceChanged();
    void performanceChanged();
    void busyChanged();
    void failed(const QString &message);

private slots:
    void refreshPolicy();
    void refreshService();
    void setReportedProfile(const QString &profile);
    void refreshPerformance();

private:
    void save(const QString &group, const QVariantMap &entries);
    void refreshProfilesDaemon();
    void setBusy(bool busy);

    QString m_editedProfile = QStringLiteral("AC");
    QString m_activeProfile;
    QVariantMap m_policy;
    QStringList m_performanceChoices;
    QString m_activePerformance;
    quint64 m_serviceGeneration = 0;
    quint64 m_performanceGeneration = 0;
    bool m_available = false;
    bool m_managedByNashi = false;
    bool m_lidPresent = false;
    bool m_canHibernate = false;
    bool m_profileSelected = false;
    bool m_busy = false;
};
