#pragma once

#include "processmodel.h"

#include <QObject>

// Le processus de l'utilisateur qui consomme le plus de processeur, pour
// la réponse « cpu » ou « lent » de la barre. Lit /proc seulement tant que
// `active` est vrai ; la première mesure arrive une seconde plus tard.
class BusyProcess : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    // Vide tant qu'aucune mesure n'est faite
    Q_PROPERTY(QString name READ name NOTIFY changed)
    Q_PROPERTY(int pid READ pid NOTIFY changed)
    // % de la machine entière, comme Nashi Monitor
    Q_PROPERTY(double cpu READ cpu NOTIFY changed)
    // On ne propose pas de terminer le bureau ni ce dont il dépend
    Q_PROPERTY(bool canTerminate READ canTerminate NOTIFY changed)

public:
    explicit BusyProcess(QObject *parent = nullptr, const QString &procPath = QStringLiteral("/proc"));

    bool active() const { return m_model.active(); }
    void setActive(bool active);
    QString name() const { return m_name; }
    int pid() const { return m_pid; }
    double cpu() const { return m_cpu; }
    bool canTerminate() const { return m_pid > 0 && !isProtected(m_name, m_pid); }

    // Demande l'arrêt poli (SIGTERM) ; faux pour un processus protégé
    Q_INVOKABLE bool terminate();

    // Les programmes de l'utilisateur qui pèsent le plus, tous leurs
    // processus réunis : { key (« g:nom »), name, cpu, memory, count,
    // protected }, pour le contrôle « programmes »
    QVariantList programs(int count) const;
    // Arrêt poli de tous les processus d'un programme de programs() ;
    // faux s'il est protégé ou déjà parti
    bool terminate(const QString &key);

    static bool isProtected(const QString &name, int pid);

signals:
    void activeChanged();
    void changed();

private:
    void update();

    ProcessModel m_model;
    QString m_name;
    int m_pid = 0;
    double m_cpu = 0;
};
