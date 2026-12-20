#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QThread>

// Ce que Flatpak sait d'une app de Flathub, d'après le résumé du dépôt
struct FlatpakAvailable {
    qint64 installedSize = 0;
    qint64 downloadSize = 0;
    QByteArray metadata;
};

// Une app Flatpak installée
struct FlatpakInstalled {
    QString ref;
    QString version;
    qint64 size = 0;
};

class FlatpakWorker;

// L'installation Flatpak du système (celle de Flathub). libflatpak bloque :
// tout passe par un fil à part, avec son propre contexte GLib, et revient
// ici par des signaux. Les opérations passent l'une après l'autre.
class FlatpakBackend : public QObject
{
    Q_OBJECT

public:
    explicit FlatpakBackend(QObject *parent = nullptr);
    ~FlatpakBackend() override;

    // Faux sans libflatpak utilisable (pas de dépôt flathub, par exemple)
    bool available() const { return m_available; }

    const QHash<QString, FlatpakInstalled> &installed() const { return m_installed; }
    const QHash<QString, FlatpakAvailable> &remote() const { return m_remote; }
    const QStringList &updates() const { return m_updates; }

    // Relit ce qui est installé et le résumé de Flathub (en cache d'abord)
    void refresh();
    // Va voir sur le réseau ce qui a une mise à jour
    void checkUpdates();
    // Télécharge le catalogue de Flathub (AppStream) s'il a changé : sans
    // lui, une installation neuve ne verrait que les paquets d'Arch
    void updateCatalog();

    // verb : « install », « remove » ou « update » ; refs complets
    // (« app/org.mozilla.firefox/x86_64/stable »). Rend le numéro de
    // l'opération, celui des signaux
    int run(const QString &verb, const QStringList &refs);
    void cancel(int operation);

signals:
    void refreshed();
    void updatesChecked();
    void catalogUpdated(bool changed);
    // 0…1, ou -1 tant que rien n'est mesurable
    void progress(int operation, double fraction);
    void finished(int operation, bool ok, const QString &error);

private:
    QThread m_thread;
    FlatpakWorker *m_worker = nullptr;
    QHash<QString, FlatpakInstalled> m_installed;
    QHash<QString, FlatpakAvailable> m_remote;
    QStringList m_updates;
    int m_next = 0;
    bool m_available = true;
};
