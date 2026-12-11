#pragma once

// Espaces automatiques : ouvrir une application d'une famille (travail,
// web, média, discussion, jeux) emmène sa fenêtre dans l'espace de cette
// famille, créé au besoin ; un espace ainsi créé disparaît quand on le
// quitte vide. Logique sans D-Bus : l'état entre par setSpaces et
// setWindows, les actions sortent en signaux. Testée dans
// tests/tst_autospaces.cpp.

#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

#include <functional>

class AutoSpaces : public QObject
{
    Q_OBJECT

public:
    // Catégories du fichier .desktop d'une application
    using Lookup = std::function<QStringList(const QString &application)>;

    // KWin n'en accepte pas davantage
    static constexpr int MaxSpaces = 20;

    explicit AutoSpaces(Lookup categories, QObject *parent = nullptr);

    // "work", "web", "media", "chat", "games", ou rien : l'application
    // reste là où elle s'ouvre
    static QString family(const QStringList &categories);
    static QString label(const QString &family);

    void setEnabled(bool enabled);
    void setSpaces(const QStringList &ids, const QStringList &names, int currentIndex);
    void setWindows(const QVariantList &windows);

    // Espaces tenus par Nashi, à garder d'une session à l'autre :
    // identifiant -> { "family", "name" }
    QVariantMap managed() const;
    void setManaged(const QVariantMap &managed);

signals:
    void managedChanged();
    // L'espace créé doit devenir l'espace courant
    void createRequested(const QString &name);
    void renameRequested(int index, const QString &name);
    void removeRequested(int index);
    // Déplacer la fenêtre, puis la montrer
    void moveRequested(const QString &window, const QString &desktop);

private:
    struct Managed
    {
        QString family;
        QString name;
        // Le nom a été vu chez KWin : s'il change ensuite, c'est
        // l'utilisateur, et l'espace n'est plus le nôtre
        bool confirmed = false;
    };

    struct Window
    {
        QString id;
        QString application;
        QStringList desktops;
    };

    void place(const Window &window, const QString &family);
    void removeEmpty();
    bool isDefaultName(const QString &name) const;
    bool isOccupied(const QString &desktop, const QString &except = {}) const;

    Lookup m_categories;
    bool m_enabled = true;

    QStringList m_ids;
    QStringList m_names;
    int m_current = -1;

    QList<Window> m_windows;
    // Fenêtres déjà vues : on ne les range qu'à leur ouverture
    QSet<QString> m_known;
    bool m_hasSnapshot = false;

    QHash<QString, Managed> m_managed;
    // Familles dont l'espace est demandé à KWin -> fenêtres en attente
    QHash<QString, QStringList> m_pending;
    // Fenêtres en route -> espace d'arrivée
    QHash<QString, QString> m_inbound;
    // Espaces dont le retrait est demandé
    QSet<QString> m_removing;
};
