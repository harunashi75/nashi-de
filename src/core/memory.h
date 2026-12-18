#pragma once

#include "activities.h"
#include "nashicore.h"

#include <QDateTime>
#include <QObject>
#include <QTimer>

#include <functional>

namespace Core {

// La mémoire de Nashi : ce sur quoi tu as travaillé, et quand. Les activités,
// les fichiers et dossiers ouverts dans les apps Nashi, les pages de Nashi
// Web, les autres apps, les téléchargements terminés. Chaque chose garde le
// moment où elle est apparue et celui où on l'a vue pour la dernière fois.
//
// Les fichiers ouverts par les autres apps viennent de recently-used.xbel,
// la liste que GTK, KDE et la plupart des apps tiennent à jour.
//
// Rien d'autre : ni le titre des fenêtres, ni le texte des notifications, ni
// ce qu'on tape. Tout reste sur l'ordinateur, s'efface après 90 jours (ou la
// durée choisie dans Réglages › Mémoire), se met en pause (« ne retiens
// rien ») et s'oublie (« oublie aujourd'hui »).
//
// On l'interroge dans la ligne : « qu'est-ce que je faisais mardi
// après-midi », « retrouve le pdf de mardi ».
class Memory : public QObject
{
    Q_OBJECT
    // « ne retiens rien » : plus rien n'est gardé jusqu'à « reprends la mémoire »
    Q_PROPERTY(bool paused READ paused NOTIFY changed)
    // Combien de jours on garde
    Q_PROPERTY(int keepDays READ keepDays NOTIFY changed)

public:
    struct Entry {
        QDateTime first;
        QDateTime last;
        QString kind;       // « file », « folder », « web », « app », « activity »
        QString title;
        QString target;     // chemin, adresse, fichier .desktop ou nom d'activité
        QString activity;   // l'activité en cours à ce moment-là
    };

    struct Sources {
        // Ce qui est ouvert (Activities::snapshot)
        std::function<QList<Activities::Item>()> items;
        // L'activité en cours, vide au repos
        std::function<QString()> activity;
        // Le nom d'une app d'après son fichier .desktop
        std::function<QString(const QString &desktopId)> appName;
        std::function<QDateTime()> now;
    };

    // Une période : [from, to)
    struct Span {
        QDateTime from;
        QDateTime to;
        QString label;      // « mardi après-midi », pour les réponses
    };

    Memory(const QString &path, const Sources &sources, QObject *parent = nullptr);
    ~Memory() override;

    static QString defaultPath();
    // Plus vieux que ça : oublié (par défaut)
    static constexpr int KeepDays = 90;
    // Les durées qu'on peut choisir
    static bool isKeepDays(int days) { return days == 7 || days == 30 || days == 90 || days == 365; }

    bool paused() const { return m_paused; }
    void setPaused(bool paused);
    int keepDays() const { return m_keepDays; }
    // Une des durées permises ; ce qui est plus vieux s'oublie tout de suite
    bool setKeepDays(int days);

    // La liste des fichiers récents des autres apps ; vide (au départ) : aucune
    void setRecentlyUsedPath(const QString &path) { m_recentPath = path; m_recentModified = {}; }
    static QString defaultRecentlyUsedPath();
    // Relit recently-used.xbel s'il a changé (sample le fait aussi)
    void importRecentlyUsed();

    const QList<Entry> &entries() const { return m_entries; }

    // Regarde ce qui est ouvert et le garde
    void sample();
    // Un téléchargement terminé, une chose vue à un instant
    void record(const QString &kind, const QString &title, const QString &target);
    // Ce qui a été là pendant cette période, du plus ancien au plus récent
    QList<Entry> during(const QDateTime &from, const QDateTime &to) const;
    // Ce qui correspond à ce texte (nom, chemin, adresse), le plus récent d'abord
    QList<Entry> find(const QString &text, const QDateTime &from = {}, const QDateTime &to = {}) const;
    // Efface la période ; sans dates : tout
    int forget(const QDateTime &from = {}, const QDateTime &to = {});

    // « mardi après-midi », « hier », « il y a 2 heures », « la semaine
    // dernière »… dans le texte. Vrai si une période y est nommée ; « rest »
    // reçoit le texte sans elle
    static bool parseSpan(const QString &text, const QDateTime &now, Span *span, QString *rest = nullptr);

    void registerIn(NashiCore &core);

public slots:
    // Les fenêtres ont changé : on regarde un peu après
    void windowsChanged();

signals:
    void changed();

private:
    ActionResult runRequest(const Intent &intent);
    QVariantList answer(const Intent &intent) const;
    QVariantMap rowFor(const Entry &entry, bool withDay) const;

    void see(const QString &kind, const QString &title, const QString &target, const QDateTime &when,
             bool now = true);
    void prune(const QDateTime &now);
    void load();
    void save();
    void saveSoon();

    QDateTime now() const;

    QString m_path;
    Sources m_sources;
    QList<Entry> m_entries;
    bool m_paused = false;
    int m_keepDays = KeepDays;
    QString m_recentPath;
    // La dernière lecture du fichier, et le plus récent de ce qu'on y a pris
    QDateTime m_recentModified;
    QDateTime m_recentSeen;
    QTimer m_sampleTimer;
    QTimer m_periodic;
    QTimer m_saveTimer;
};

}
