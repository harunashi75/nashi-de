#pragma once

#include "storelogic.h"

#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>

class QProcess;

// Ce que pacman -Si dit d'un paquet des dépôts
struct PacmanInfo {
    QString version;
    QString repo;
    QString license;
    qint64 installedSize = 0;
};

// Les paquets d'Arch. Lire (installés, dépôts, mises à jour) se fait en
// utilisateur ; installer et retirer passent par nashi-store-pacman, lancé
// en root par pkexec, une opération à la fois.
class PacmanBackend : public QObject
{
    Q_OBJECT

public:
    explicit PacmanBackend(QObject *parent = nullptr);

    bool available() const { return !m_pacman.isEmpty(); }
    // pkexec et l'assistant sont là : on peut installer
    bool canChange() const;

    const QSet<QString> &installed() const { return m_installed; }
    // Les paquets installés qui ne viennent d'aucun dépôt (l'AUR, ou
    // construits à la main), avec leur version
    const QHash<QString, QString> &foreign() const { return m_foreign; }
    const QHash<QString, PacmanInfo> &info() const { return m_info; }
    // Les paquets d'Arch avec une mise à jour (checkupdates) ; -1 : pas vérifié
    int updateCount() const { return m_updates; }
    const QStringList &updateNames() const { return m_updateNames; }

    // Relit les paquets installés
    void refresh();
    // Ce que les dépôts savent de ces paquets : ceux qui n'y sont pas
    // manquent ensuite dans info()
    void describe(const QStringList &packages);
    void checkUpdates();

    // verb : « install », « deps » (comme dépendances) ou « remove » avec des
    // noms de paquets ; « local » ou « local-deps » avec des fichiers
    // construits par makepkg
    int run(const QString &verb, const QStringList &packages);
    void cancel(int operation);

    // Pour les tests : un autre programme que pacman, pkexec et l'assistant
    void setPrograms(const QString &pacman, const QStringList &privileged, const QString &checkupdates);

signals:
    void refreshed();
    void described();
    void updatesChecked();
    void progress(int operation, double fraction);
    void finished(int operation, bool ok, const QString &error);

private:
    void startNext();

    struct Job {
        int operation = 0;
        QString verb;
        QStringList packages;
    };

    QString m_pacman;
    QString m_checkupdates;
    // pkexec et l'assistant
    QStringList m_privileged;
    QSet<QString> m_installed;
    QHash<QString, QString> m_foreign;
    QHash<QString, PacmanInfo> m_info;
    QStringList m_updateNames;
    int m_updates = -1;
    QList<Job> m_queue;
    QProcess *m_running = nullptr;
    int m_runningOperation = 0;
    int m_next = 0;
};
