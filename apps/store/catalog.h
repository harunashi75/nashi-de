#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>

#include <memory>

namespace AppStream { class Pool; class Component; }

// Un logiciel du Store, toutes sources réunies : Firefox de Flathub et
// Firefox d'Arch sont la même entrée, avec deux sources
struct StoreApp {
    QString id;
    QString name;
    QString summary;
    QString description;
    QString developer;
    QString license;
    // La dernière version annoncée par le catalogue
    QString version;
    QString category;
    QStringList categories;
    QStringList keywords;
    // Vérifié par Flathub (l'éditeur est bien celui qu'il dit)
    bool verified = false;
    // « app/org.mozilla.firefox/x86_64/stable », vide sans Flatpak
    QString flatpakRef;
    // Le paquet d'Arch et son dépôt (« extra », « multilib »)
    QString archPackage;
    QString archRepo;
    // Ce qui se lance : le nom de l'app Flatpak, le fichier .desktop d'Arch
    QString desktopId;
    // Ses autres identifiants (le même logiciel chez Arch et sur Flathub)
    QStringList aliases;

    QString flatpakName() const { return flatpakRef.section(u'/', 1, 1); }
    // Les mots où chercher, sans le nom
    QString words() const;
};

// Le catalogue AppStream du système : celui d'Arch (archlinux-appstream-data)
// et celui de Flathub (téléchargé par Flatpak), chargés une fois
class StoreCatalog : public QObject
{
    Q_OBJECT

public:
    explicit StoreCatalog(QObject *parent = nullptr);
    ~StoreCatalog() override;

    bool ready() const { return m_ready; }
    // Charge, ou recharge : la liste d'avant reste jusqu'à la nouvelle
    void load();

    const StoreApp *app(const QString &id) const;
    // Dans l'ordre du catalogue (par nom)
    const QList<StoreApp> &apps() const { return m_apps; }
    // L'app d'un paquet d'Arch ou d'un nom Flatpak
    const StoreApp *byArchPackage(const QString &package) const;
    const StoreApp *byFlatpakName(const QString &name) const;

    // Pour les tests : un catalogue écrit à la main
    void setApps(const QList<StoreApp> &apps);
    // Garde seulement les sources d'Arch dont le paquet existe encore dans
    // les dépôts (le catalogue peut avoir du retard)
    void keepArchPackages(const QSet<QString> &available);

signals:
    void loaded();

private:
    void build();
    void index();

    std::unique_ptr<AppStream::Pool> m_pool;
    QList<StoreApp> m_apps;
    QHash<QString, qsizetype> m_byId;
    QHash<QString, qsizetype> m_byArch;
    QHash<QString, qsizetype> m_byFlatpak;
    bool m_ready = false;
    bool m_loading = false;
};
