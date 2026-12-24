#pragma once

#include <QDBusContext>
#include <QDBusMessage>
#include <QList>
#include <QObject>

#include <functional>
#include <QString>
#include <QStringList>

class Store;

// org.nashi.Store sur le bus de session : la ligne (Nashi Core) installe,
// retire et cherche par lui ; un second lancement montre la fenêtre du
// premier. Les réponses en liste sont du JSON (les lignes de Store::row).
// Chercher et montrer est ouvert à tous ; ce qui change le système n'est
// accepté que du bureau et de Réglages : les autres passent par Nashi Core,
// qui demande l'accord de l'utilisateur.
class StoreService : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.nashi.Store")

public:
    static constexpr auto Service = "org.nashi.Store";
    static constexpr auto Path = "/org/nashi/Store";

    // trusted : les exécutables qui peuvent installer, retirer, mettre à jour
    StoreService(Store *store, const QStringList &trusted, QObject *parent = nullptr);

    // Prend le nom sur le bus ; faux s'il est déjà à un autre Store
    bool registerOnBus();

public Q_SLOTS:
    // page : « discover », « installed », « updates » ; id : une fiche ;
    // query : ce qui est tapé
    void Show(const QString &page, const QString &id, const QString &query);
    bool Ready() const;
    // Avant que le catalogue soit lu, la réponse attend qu'il le soit
    QString Find(const QString &query, int limit);
    // Cherche aussi dans l'AUR : la réponse attend l'AUR (quelques secondes
    // au plus). Rien pour un souhait (« un navigateur »).
    QString FindAur(const QString &query, int limit);
    QString Details(const QString &id) const;
    QString Sets();
    bool Install(const QString &id, const QString &source);
    bool Remove(const QString &id);
    bool Update(const QString &id);
    int UpdateAll();
    int InstallSet(const QString &set);
    bool Launch(const QString &id);
    // Le système et les logiciels
    int UpdateCount() const;
    // Les logiciels à mettre à jour (Flathub, l'AUR), en JSON, une fois le
    // catalogue lu et la vérification finie ; refresh : vérifier à nouveau
    QString Updates(bool refresh);
    // Les paquets d'Arch à mettre à jour ; -1 : pas encore vu
    int SystemUpdates() const;
    // Le système, sans terminal ; et avec les logiciels ensuite. La surface
    // montre l'avancement
    // « started », « nothing » (rien à mettre à jour) ou « busy »
    QString UpdateSystem();
    QString UpdateEverything();
    // Le bureau, une fois par jour : vérifier, et l'annoncer s'il le faut.
    // « known », ou rien si les dépôts n'ont pas répondu
    QString CheckUpdates();
    // Arrête ce qui attend ou se télécharge ; retire ce qui est déjà là
    void Cancel(const QString &id);

Q_SIGNALS:
    Q_SCRIPTABLE void Started(const QString &id, const QString &verb);
    Q_SCRIPTABLE void Done(const QString &id, const QString &verb, bool ok, const QString &message);
    // La vérification du jour a abouti : c'est le moment d'annoncer
    void updatesChecked();
    // Pour la fenêtre
    void showRequested(const QString &page, const QString &id, const QString &query);

private:
    struct Pending {
        QDBusMessage message;
        std::function<QString()> answer;
        // Attendre aussi la fin de la vérification des mises à jour
        bool checked = false;
    };

    // La réponse tout de suite, ou quand le catalogue sera lu
    QString whenReady(std::function<QString()> answer, bool checked = false);

    // Faux, et l'appel est refusé, s'il vient d'un autre programme
    bool callerMayAct();
    QString startUpdate(bool everything);

    Store *m_store;
    QStringList m_trusted;
    QList<Pending> m_pending;
    // Les réponses qui attendent l'AUR, par clé de recherche
    struct AurPending {
        int id = 0;
        QString query;
        int limit = 0;
        QDBusMessage message;
    };
    void answerAur(const AurPending &pending);
    QList<AurPending> m_aurPending;
    int m_aurNext = 0;
};
