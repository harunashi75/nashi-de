#pragma once

#include <QList>
#include <QObject>
#include <QPointer>
#include <QQmlEngine>
#include <QVariantList>

class QQuickWebEngineProfile;
class QQuickWindow;
class Downloads;

// Nashi Web sur D-Bus (org.nashi.Web, /org/nashi/Web). Chaque page est une
// fenêtre sans chrome ; Nashi Core les ouvre, les cherche et les ferme. « target »
// désigne une page par son titre ou son adresse (« youtube ») ; vide : la page
// au premier plan, sinon la dernière ouverte.
class PageManager : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.nashi.Web")
    // Téléchargements en cours, que la page montre dans son coin
    Q_PROPERTY(int downloading READ downloading NOTIFY downloadingChanged SCRIPTABLE false)

public:
    static constexpr auto Name = "org.nashi.Web";
    static constexpr auto Path = "/org/nashi/Web";

    // Toutes les pages partagent « profile » : cookies et connexions
    explicit PageManager(QQmlEngine *engine, QQuickWebEngineProfile *profile, QObject *parent = nullptr);

    bool publish();
    int pageCount() const;

    // Une page (Page.qml) veut une nouvelle fenêtre : connexion « avec
    // Google », lien ouvert ailleurs. Rend la page vide qui l'accueillera ;
    // la page d'origine y charge la demande (request.openIn), ce qui garde le
    // lien entre les deux (window.opener)
    Q_INVOKABLE QObject *openPopup(const QRect &geometry, bool background);
    // Ce qu'on tape dans l'adresse : un site nommé, une adresse, sinon une
    // recherche
    Q_INVOKABLE QUrl addressFor(const QString &text) const;
    // « youtube.com » pour https://www.youtube.com/…
    Q_INVOKABLE QString hostName(const QUrl &url) const;
    void watchDownloads(Downloads *downloads);
    int downloading() const;

signals:
    void pagesChanged();
    void downloadingChanged();

public slots:
    // Ouvre l'adresse (http ou https seulement) dans une nouvelle page. Rend
    // son identifiant, vide si l'adresse n'est pas permise
    QString Open(const QString &url);
    // La même, redescendue jusqu'où on l'avait laissée (reprendre une activité)
    QString OpenAt(const QString &url, int scroll);
    QString Search(const QString &query);
    // Faux si aucune page ne correspond
    bool Back(const QString &target);
    bool Forward(const QString &target);
    bool Reload(const QString &target);
    bool Close(const QString &target);
    // Les pages : { id, title, url, scroll, active }
    QVariantList Pages();
    // Ferme toutes les pages et arrête le service (Réglages › Web, avant d'effacer
    // les données)
    void Quit();

private:
    QString open(const QUrl &url, int scroll = 0);
    QQuickWindow *create(const QUrl &url, const QRect &geometry, bool activate, int scroll = 0);
    QQuickWindow *find(const QString &target) const;
    void prune();

    QQmlEngine *m_engine;
    QQuickWebEngineProfile *m_profile;
    QList<QPointer<QQuickWindow>> m_pages;
    int m_next = 1;
    Downloads *m_downloads = nullptr;
};
