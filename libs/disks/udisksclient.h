#pragma once

#include <QDBusObjectPath>
#include <QList>
#include <QMap>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

#include <functional>
#include <utility>

class QDBusMessage;

// Réponse de GetManagedObjects : objet → interface → propriétés
using UDisksInterfaces = QMap<QString, QVariantMap>;
using UDisksObjects = QMap<QDBusObjectPath, UDisksInterfaces>;
Q_DECLARE_METATYPE(UDisksInterfaces)
Q_DECLARE_METATYPE(UDisksObjects)

// Octets utilisés et totaux d'un point de montage ; (-1, -1) si inconnus
using UsageLookup = std::function<std::pair<qint64, qint64>(const QString &mountPoint)>;

// Disques et volumes vus par UDisks2 (D-Bus système), avec les actions
// de gestion : monter, formater, partitionner, éjecter.
// Les actions passent par UDisks : polkit demande le mot de passe à
// l'agent de la session quand il le faut.
class UDisksClient : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY drivesChanged)
    Q_PROPERTY(QVariantList drives READ drives NOTIFY drivesChanged)
    Q_PROPERTY(QStringList supportedFilesystems READ supportedFilesystems NOTIFY drivesChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString busyText READ busyText NOTIFY busyChanged)

public:
    explicit UDisksClient(QObject *parent = nullptr);

    bool available() const { return m_available; }
    QVariantList drives() const { return m_drives; }
    QStringList supportedFilesystems() const { return m_filesystems; }
    bool busy() const { return m_busy; }
    QString busyText() const { return m_busyText; }

    // Construit la liste des disques à partir d'un instantané d'UDisks.
    // Sans accès au bus : c'est ce que vérifient les tests.
    static QVariantList buildDrives(const UDisksObjects &objects, const UsageLookup &usage = {});

    // Les propriétés « ay » et « aay » d'UDisks sont des chaînes d'octets
    static QString byteString(const QVariant &value);
    static QStringList byteStrings(const QVariant &value);

    // Le disque ou le volume est-il celui du système en marche ?
    static bool isSystemMountPoint(const QString &mountPoint);

    Q_INVOKABLE QString formatSize(qint64 bytes) const;
    Q_INVOKABLE QVariantMap drive(const QString &path) const;
    Q_INVOKABLE bool canFormat(const QString &filesystem) const;

    // Pour la clé (Lieux) : démonte tout ce qui est monté sur ce disque
    void unmountAll(const QString &drive, const std::function<void()> &then);

public slots:
    void refresh();

    void mount(const QString &block);
    void unmount(const QString &block);
    // Démonte tout, puis retire le support (ou éteint le disque)
    void eject(const QString &drive);
    void powerOff(const QString &drive);

    void format(const QString &block, const QString &filesystem, const QString &label,
                bool erase);
    void setLabel(const QString &block, const QString &label);
    void deletePartition(const QString &block);
    // block : le disque entier ; la table de partitions doit exister
    void createPartition(const QString &block, qulonglong offset, qulonglong size,
                         const QString &filesystem, const QString &label);
    // table : « gpt » ou « dos »
    void createTable(const QString &drive, const QString &table);
    // Efface le disque, crée la table puis une seule partition formatée
    // (le formatage d'une clé USB)
    void formatWholeDrive(const QString &drive, const QString &table, const QString &filesystem,
                          const QString &label);
    void check(const QString &block);
    void repair(const QString &block);

signals:
    void drivesChanged();
    void busyChanged();
    void failed(const QString &message);
    void done(const QString &message);

private:
    using Reply = std::function<void(const QDBusMessage &)>;

    void loadObjects();
    void call(const QString &path, const QString &interface, const QString &method,
              const QVariantList &arguments, const QString &busyText, const Reply &onReply);
    void simpleCall(const QString &path, const QString &interface, const QString &method,
                    const QVariantList &arguments, const QString &busyText,
                    const QString &doneText);
    void setBusy(bool busy, const QString &text = {});
    QStringList mountedBlocksOf(const QString &path) const;
    void unmountEach(QStringList blocks, const std::function<void()> &then);

    static QString translateError(const QString &name, const QString &message);

    UDisksObjects m_objects;
    QVariantList m_drives;
    QStringList m_filesystems;
    QTimer m_refreshTimer;
    bool m_available = false;
    bool m_busy = false;
    int m_pending = 0;
    QString m_busyText;
};
