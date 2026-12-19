#pragma once

#include "nashicore.h"

#include <QDateTime>
#include <QHash>
#include <QObject>
#include <QRect>
#include <QSet>
#include <QStringList>
#include <QTimer>
#include <QVariantList>

#include <functional>

namespace Core {

// Les activités remplacent les espaces de travail. Une activité, c'est ce sur
// quoi tu travailles : un nom et ce qui était ouvert (tes apps avec leurs
// fichiers, les pages de Nashi Web, les autres apps). On la commence, on la
// range (ses fenêtres se ferment, elle est gardée telle quelle), on la
// reprend (tout revient).
//
// Ce qui est ouvert pendant une activité en fait partie : elle est gardée au
// fil du travail, et une session coupée en plein milieu se reprend à la
// connexion suivante.
//
// Nashi Spatial, phase 4 : une surface se met aussi en hibernation. Ce qu'elle
// montre est gardé, son application se ferme (ses ressources sont libérées) et
// elle revient plus tard telle quelle. Une surface endormie appartient à
// l'activité en cours, ou à aucune ; elle ne revient pas avec la reprise de
// l'activité, seulement quand on la réveille.
class Activities : public QObject
{
    Q_OBJECT
    // L'activité en cours, vide au repos
    Q_PROPERTY(QString current READ current NOTIFY changed)
    // Celle que l'écran de repos propose de reprendre, vide sinon
    Q_PROPERTY(QString proposal READ proposal NOTIFY changed)
    // { name, count, updated, current }, la plus récente d'abord
    Q_PROPERTY(QVariantList list READ list NOTIFY changed)

public:
    // Ce qui est gardé d'une fenêtre ou d'une page
    struct Item {
        QString kind;          // « app » ou « web »
        QString app;           // fichier .desktop (« org.nashi.Editor »)
        QString title;
        QString program;       // une app Nashi : relancée avec ses arguments
        QStringList arguments;
        QString url;           // une page de Nashi Web
        int scroll = 0;        // … et jusqu'où on l'avait descendue
        // Sa place : position et taille (cadre compris), agrandie, réduite
        QRect rect;
        bool maximized = false;
        bool minimized = false;
        // En hibernation : sa fenêtre est fermée, on la réveille à la demande
        bool hibernated = false;
        QString key;           // … son identifiant, et depuis quand elle dort
        QDateTime slept;

        bool operator==(const Item &) const = default;
    };

    struct Activity {
        QString name;
        // Nommée par Nashi (« Activité du 19 décembre », « … (2) ») : le
        // jour et le numéro, le nom se refait dans la langue de l'écran.
        // Jour invalide : nommée par l'utilisateur
        QDate day;
        int number = 0;
        QDateTime created;
        QDateTime updated;
        QList<Item> items;
    };

    // Ce qu'on sait d'un processus : sa ligne de commande et le dossier de son
    // premier enfant (le shell d'un terminal)
    struct Process {
        QStringList argv;
        QString childDirectory;
        // Le premier enfant a lui-même des enfants (un programme tourne dans
        // le shell d'un terminal), ou il y a plusieurs enfants (des onglets)
        bool busy = false;
    };

    // Le lien avec le bureau ; les tests le remplacent
    struct Sources {
        // Les fenêtres : { internalId, desktopFileName, resourceClass, title, pid }
        std::function<QVariantList()> windows;
        std::function<Process(qint64 pid)> process;
        // Les pages de Nashi Web : { title, url }
        std::function<QVariantList()> pages;
        std::function<void(const QString &url, int scroll)> openPage;
        std::function<void(const QString &desktopId)> launchApp;
        std::function<bool(const QString &program, const QStringList &arguments)> run;
        std::function<void(const QString &internalId)> closeWindow;
        // Remet une fenêtre revenue à la place qu'elle avait (Item::rect,
        // maximized, minimized) ; le bureau décide de ce qu'il en fait
        // (Nashi Spatial dispose lui-même les fenêtres)
        std::function<void(const QString &internalId, const Item &place)> place;
    };

    Activities(const QString &path, const Sources &sources, QObject *parent = nullptr);

    static QString defaultPath();

    QString current() const { return m_current; }
    QString proposal() const { return m_proposal; }
    QVariantList list() const;
    const QList<Activity> &activities() const { return m_activities; }

    Q_INVOKABLE void start(const QString &name);
    Q_INVOKABLE void resume(const QString &name);
    Q_INVOKABLE void leave();
    // L'écran de repos ne propose plus de reprendre
    Q_INVOKABLE void later();

    // Ce qui est ouvert maintenant, tel qu'une activité le garde
    QList<Item> snapshot() const;
    // Ce que montre cette fenêtre (son fichier, sa page) ; « kind » vide si
    // elle n'existe plus ou n'est pas une fenêtre d'activité
    Item itemFor(const QString &internalId) const;
    // Les noms qui commencent par ce texte (sans accents ni majuscules)
    QStringList matching(const QString &text) const;

    // L'hibernation d'une fenêtre. Falling : elle se ferme et sera gardée
    // une fois fermée (une app qui demande d'enregistrer peut refuser) ;
    // Incompatible : son application ne sait pas revenir où elle en était ;
    // Busy : un programme tourne encore dedans (un terminal)
    enum class Sleep { NotFound, Falling, Incompatible, Busy };
    // « key » reçoit l'identifiant qui la réveillera
    Sleep hibernate(const QString &internalId, QString *key = nullptr);
    // Les surfaces endormies de l'activité en cours (ou hors activité),
    // la plus récente d'abord : { key, title, app, slept }
    QVariantList asleep() const;
    // Faux si elle ne dort pas (ou plus)
    bool wake(const QString &key);

    void registerIn(NashiCore &core);

public slots:
    // Les fenêtres ont changé : l'activité en cours est gardée un peu après
    void windowsChanged();

signals:
    void changed();

private:
    ActionResult runRequest(const Intent &intent);
    QVariantList answer(const Intent &intent) const;
    QVariantList suggest(const QString &text) const;

    ActionResult doStart(const QString &name);
    ActionResult doResume(const QString &name);
    ActionResult doLeave();
    ActionResult doRename(const QString &name);
    ActionResult doForget(const QString &name);

    Activity *find(const QString &name);
    const Activity *find(const QString &name) const;
    // Garde ce qui est ouvert dans l'activité en cours, sans rien fermer
    void keep();
    void closeAll();
    void restore(const Activity &activity);
    // Relance ce que montrait une fenêtre
    void bringBack(const Item &item);
    // Ces fenêtres vont revenir : elles reprendront leur place
    void expect(const QList<Item> &items);
    // Les surfaces endormies là où l'on est (activité en cours, ou aucune)
    QList<Item> sleeping() const;
    // Garde ce qui est ouvert (live, l'activité seulement) et ce qui dort
    void setSleeping(const QList<Item> &live, const QList<Item> &asleep);
    // Les fenêtres en train de se fermer pour l'hibernation sont fermées
    void fallAsleep();
    // Les fenêtres arrivées depuis la reprise reprennent leur place
    void placeArrivals();
    void load();
    void save() const;
    // Le nom d'une activité nommée par Nashi, dans la langue du moment
    static QString automaticName(const QDate &day, int number);
    // La langue a changé : les noms donnés par Nashi suivent
    void retitle();

    QString m_path;
    Sources m_sources;
    QList<Activity> m_activities;
    QString m_current;
    QString m_proposal;
    QTimer m_keepTimer;
    // Juste après une reprise, les fenêtres arrivent une à une : on attend
    // qu'elles soient là avant de garder quoi que ce soit
    QDateTime m_quietUntil;
    // Ce qui attend encore sa fenêtre, et les fenêtres déjà là à la reprise
    QList<Item> m_toPlace;
    QSet<QString> m_known;
    QDateTime m_placeUntil;
    // Hors activité, les surfaces endormies
    QList<Item> m_loose;
    // Fenêtres qui se ferment pour l'hibernation : ce qu'elles montraient, et
    // jusqu'à quand on attend (passé ce délai, l'app a refusé de se fermer)
    struct Falling {
        Item item;
        QDateTime until;
    };
    QHash<QString, Falling> m_falling;
};

}
