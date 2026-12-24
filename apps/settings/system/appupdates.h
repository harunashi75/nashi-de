#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

// Les mises à jour vues de Réglages : c'est le Store (org.nashi.Store, lancé
// par D-Bus au besoin) qui sait et qui fait. Réglages les compte et l'ouvre.
class AppUpdates : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Le Store est là (installé, il répond)
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(bool checked READ checked NOTIFY changed)
    Q_PROPERTY(bool checking READ checking NOTIFY changed)
    // Le système et les logiciels
    Q_PROPERTY(int count READ count NOTIFY changed)

public:
    explicit AppUpdates(QObject *parent = nullptr);

    bool available() const { return m_available; }
    bool checked() const { return m_checked; }
    bool checking() const { return m_checking; }
    int count() const { return m_count; }

    // refresh : demander au Store de vérifier à nouveau
    Q_INVOKABLE void check(bool refresh = true);
    Q_INVOKABLE void openStore();

signals:
    void changed();
    void failed(const QString &message);

private:
    int m_count = 0;
    bool m_available = true;
    bool m_checked = false;
    bool m_checking = false;
};
