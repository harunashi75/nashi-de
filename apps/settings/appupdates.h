#pragma once

#include <QObject>
#include <QSet>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// Les mises à jour des logiciels (Flathub, l'AUR) dans Réglages : c'est le
// Store (org.nashi.Store, lancé par D-Bus au besoin) qui sait et qui fait ;
// Réglages demande, montre et relaie « mets à jour ».
class AppUpdates : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Le Store est là (installé, il répond)
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(bool checked READ checked NOTIFY changed)
    Q_PROPERTY(bool checking READ checking NOTIFY changed)
    // { id, name, source, busy }
    Q_PROPERTY(QVariantList apps READ apps NOTIFY changed)
    // Des mises à jour sont en cours dans le Store
    Q_PROPERTY(bool busy READ busy NOTIFY changed)

public:
    explicit AppUpdates(QObject *parent = nullptr);

    bool available() const { return m_available; }
    bool checked() const { return m_checked; }
    bool checking() const { return m_checking; }
    QVariantList apps() const { return m_apps; }
    bool busy() const { return !m_running.isEmpty(); }

    // refresh : demander au Store de vérifier à nouveau
    Q_INVOKABLE void check(bool refresh = true);
    Q_INVOKABLE void updateAll();
    Q_INVOKABLE void openStore();

    // La réponse du Store (JSON de ses rangées) en lignes pour la page
    static QVariantList rows(const QString &json);

signals:
    void changed();
    void failed(const QString &message);

private slots:
    void storeStarted(const QString &id, const QString &verb);
    void storeDone(const QString &id, const QString &verb, bool ok, const QString &message);

private:
    QVariantList m_apps;
    QSet<QString> m_running;
    bool m_available = true;
    bool m_checked = false;
    bool m_checking = false;
};
