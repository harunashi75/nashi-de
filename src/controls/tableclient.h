#pragma once

#include <QDBusConnection>
#include <QDBusServiceWatcher>
#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>

// Le tableau (ou la page) ouvert dans l'Atelier, pour les demandes de la ligne (« trie
// par rareté », « combien de rares »). Chaque Atelier publie org.nashi.Table ;
// on s'adresse à celui qu'on a touché en dernier. Le bureau ne l'attend jamais :
// il garde une copie de chacun, relue quand l'Atelier annonce un changement.
class TableClient : public QObject
{
    Q_OBJECT

public:
    struct State {
        QString service;
        QString name;           // vide : aucun tableau ouvert
        QStringList columns;
        QStringList rows;       // cases séparées par des tabulations
        QString kind = QStringLiteral("table"); // ou « page » : alors ni colonnes ni lignes
    };

    explicit TableClient(const QDBusConnection &bus = QDBusConnection::sessionBus(), QObject *parent = nullptr);

    virtual State current() const;
    virtual void ask(const QString &service, const QString &verb, const QString &value);

    // La colonne que désigne « rareté » ou « rarete », -1 sinon
    static int column(const QStringList &columns, const QString &word);
    // Les lignes dont une case contient ce mot (« rares » : « rare »)
    static int count(const QStringList &rows, const QString &word);

signals:
    void changed();

private slots:
    void refresh();

private:
    void fetch(const QString &service);
    void forget(const QString &service);

    struct Copy {
        State state;
        qlonglong stamp = 0;
    };
    QDBusConnection m_bus;
    QDBusServiceWatcher m_watcher;
    QHash<QString, Copy> m_copies;
};
