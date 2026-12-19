#pragma once

#include "nashicore.h"

#include <QDateTime>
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
};

}
