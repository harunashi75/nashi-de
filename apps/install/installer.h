#pragma once

#include <QHash>
#include <QObject>
#include <QSet>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QProcess;
class QTemporaryFile;

// Choix de l'installation et lancement de nashi-install-run (pkexec).
// Les étapes de l'interface lisent leurs listes ici ; l'installation se
// suit par step, progress et failed/finished.
class Installer : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QVariantList languages READ languages CONSTANT)
    Q_PROPERTY(QString language READ language NOTIFY languageChanged)
    Q_PROPERTY(QVariantList layouts READ layouts CONSTANT)
    Q_PROPERTY(QVariantList timezones READ timezones CONSTANT)
    Q_PROPERTY(QString defaultTimezone READ defaultTimezone CONSTANT)
    Q_PROPERTY(QVariantList disks READ disks NOTIFY disksChanged)
    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(bool finished READ finished NOTIFY stateChanged)
    Q_PROPERTY(QString step READ step NOTIFY stateChanged)
    Q_PROPERTY(int progress READ progress NOTIFY stateChanged)
    Q_PROPERTY(QString errorCode READ errorCode NOTIFY stateChanged)
    Q_PROPERTY(QString errorDetail READ errorDetail NOTIFY stateChanged)
    Q_PROPERTY(QString logPath READ logPath CONSTANT)
    // Démarré en UEFI ? Nashi OS ne s'installe pas en BIOS (le live, si)
    Q_PROPERTY(bool uefi READ uefi CONSTANT)

public:
    explicit Installer(QObject *parent = nullptr);
    ~Installer() override;

    QVariantList languages() const { return m_languages; }
    QString language() const { return m_language; }
    QVariantList layouts() const { return m_layouts; }
    QVariantList timezones() const { return m_timezones; }
    QString defaultTimezone() const;
    QVariantList disks() const { return m_disks; }
    bool running() const { return m_running; }
    bool finished() const { return m_finished; }
    QString step() const { return m_step; }
    int progress() const { return m_progress; }
    QString errorCode() const { return m_errorCode; }
    QString errorDetail() const { return m_errorDetail; }
    QString logPath() const;
    bool uefi() const;

    // Langue de l'installateur et du système installé (« fr_CA.UTF-8 »)
    Q_INVOKABLE void setLanguage(const QString &locale);
    // Disposition proposée pour une langue : « fr_CA » → « ca », sinon
    // le pays s'il existe dans XKB, sinon « us »
    Q_INVOKABLE QString layoutForLanguage(const QString &locale) const;
    Q_INVOKABLE QVariantList variants(const QString &layout) const;

    Q_INVOKABLE void refreshDisks();

    // Problème du nom, en texte à afficher ; vide s'il convient
    Q_INVOKABLE QString usernameProblem(const QString &name) const;
    Q_INVOKABLE QString hostnameProblem(const QString &name) const;
    Q_INVOKABLE QString suggestUsername(const QString &fullName) const;
    Q_INVOKABLE QString suggestHostname(const QString &username) const;

    // choices : disk, hostname, username, fullName, password, locale,
    // layout, variant, timezone, autologin, mode (disk, free, partition),
    // partition, encrypt, passphrase, light (sans plasma-workspace),
    // homePartition (un /home gardé, non formaté)
    Q_INVOKABLE void start(const QVariantMap &choices);
    Q_INVOKABLE void reboot();

signals:
    void languageChanged();
    void disksChanged();
    void stateChanged();

private:
    // Dans le live : la langue de Nashi suit celle choisie ici
    void followInLive(const QString &locale);

    void readOutput();
    void fail(const QString &code, const QString &detail = {});

    QVariantList m_languages;
    QString m_language;
    QVariantList m_layouts;
    QHash<QString, QVariantList> m_variants;
    QVariantList m_timezones;
    QVariantList m_disks;
    QSet<QString> m_takenNames;

    QProcess *m_process = nullptr;
    QTemporaryFile *m_config = nullptr;
    QByteArray m_pending;
    bool m_running = false;
    bool m_finished = false;
    QString m_step;
    int m_progress = 0;
    QString m_errorCode;
    QString m_errorDetail;
};
