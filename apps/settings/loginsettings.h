#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <functional>
#include <memory>
#include <vector>

class QFile;

// Écran de connexion de KDE (Plasma Login Manager), réglé sans son module
// kcm_plasmalogin : /etc/plasmalogin.conf est écrit par l'assistant KAuth
// installé avec le gestionnaire (actions save et sync), après accord de
// polkit. Les changements s'accumulent, puis apply() les enregistre en une
// fois (un seul mot de passe).
class LoginSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Réglages en cours : autologinUser, autologinSession, relogin,
    // preselectedUser, preselectedSession, showClock, wallpaper (image
    // d'origine, "" = fond par défaut), wallpaperUnknown (image choisie
    // ailleurs, impossible à recopier)
    Q_PROPERTY(QVariantMap settings READ settings NOTIFY settingsChanged)
    Q_PROPERTY(bool dirty READ dirty NOTIFY settingsChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    // Plasma Login Manager installé (son compte et son assistant existent)
    Q_PROPERTY(bool available READ available CONSTANT)
    // Sessions installées : { id, name } (id = nom du fichier .desktop)
    Q_PROPERTY(QVariantList sessions READ sessions CONSTANT)

public:
    using Runner = std::function<void(const QString &action, const QVariantMap &args,
                                      std::function<void(const QString &error)> done)>;

    explicit LoginSettings(QObject *parent = nullptr);
    // Pour les tests : autre fichier, autre dossier du compte plasmalogin,
    // et un exécutant à la place de KAuth
    LoginSettings(const QString &configFile, const QString &greeterHome, Runner runner, QObject *parent = nullptr);
    ~LoginSettings() override;

    QVariantMap settings() const { return m_settings; }
    bool dirty() const { return m_settings != m_saved; }
    bool busy() const { return m_busy; }
    bool available() const { return m_available; }
    QVariantList sessions() const;

    Q_INVOKABLE void set(const QString &key, const QVariant &value);
    Q_INVOKABLE void revert();
    Q_INVOKABLE void apply();
    // Copie clavier, écrans, polices et couleurs vers l'écran de connexion
    Q_INVOKABLE void syncUserSettings();

    // Contenu complet du fichier à écrire, et arguments du fond d'écran
    // (fichiers ouverts gardés dans openFiles jusqu'à la fin de l'envoi)
    QString buildConfig(QVariantMap *wallpaperArgs, std::vector<std::unique_ptr<QFile>> *openFiles) const;

signals:
    void settingsChanged();
    void busyChanged();
    void failed(const QString &message);
    void applied();
    void synced();

private:
    void load();
    void run(const QString &action, const QVariantMap &args, std::function<void()> success);
    QString greeterWallpaper(const QString &fileName) const;

    QString m_configFile;
    QString m_greeterHome;
    Runner m_runner;
    QVariantMap m_settings;
    QVariantMap m_saved;
    std::vector<std::unique_ptr<QFile>> m_openFiles;
    bool m_busy = false;
    bool m_available = false;
};
