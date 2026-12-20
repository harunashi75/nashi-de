#pragma once

#include <QObject>
#include <QString>

class Store;

// org.nashi.Store sur le bus de session : la ligne (Nashi Core) installe,
// retire et cherche par lui ; un second lancement montre la fenêtre du
// premier. Les réponses en liste sont du JSON (les lignes de Store::row).
class StoreService : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.nashi.Store")

public:
    static constexpr auto Service = "org.nashi.Store";
    static constexpr auto Path = "/org/nashi/Store";

    explicit StoreService(Store *store, QObject *parent = nullptr);

    // Prend le nom sur le bus ; faux s'il est déjà à un autre Store
    bool registerOnBus();

public Q_SLOTS:
    // page : « discover », « installed », « updates » ; id : une fiche ;
    // query : ce qui est tapé
    void Show(const QString &page, const QString &id, const QString &query);
    bool Ready() const;
    QString Find(const QString &query, int limit) const;
    QString Details(const QString &id) const;
    QString Sets() const;
    bool Install(const QString &id, const QString &source);
    bool Remove(const QString &id);
    bool Update(const QString &id);
    int UpdateAll();
    int InstallSet(const QString &set);
    bool Launch(const QString &id);
    int UpdateCount() const;

Q_SIGNALS:
    Q_SCRIPTABLE void Started(const QString &id, const QString &verb);
    Q_SCRIPTABLE void Done(const QString &id, const QString &verb, bool ok, const QString &message);
    // Pour la fenêtre
    void showRequested(const QString &page, const QString &id, const QString &query);

private:
    Store *m_store;
};
