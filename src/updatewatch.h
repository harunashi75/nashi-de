#pragma once

#include <QDateTime>
#include <QObject>
#include <QTimer>

#include <functional>

// Une fois par jour, demande au Store de chercher les mises à jour ; c'est lui
// qui les annonce. Un peu après la connexion, et seulement avec un réseau.
class UpdateWatch : public QObject
{
    Q_OBJECT

public:
    // check rend « ok » : faux si les dépôts n'ont pas répondu
    using Check = std::function<void(const std::function<void(bool ok)> &done)>;

    UpdateWatch(Check check, std::function<bool()> online, QObject *parent = nullptr);

    static bool due(const QDateTime &checked, const QDateTime &now);
    void look();

private:
    Check m_check;
    std::function<bool()> m_online;
    QTimer m_timer;
    bool m_checking = false;
};
