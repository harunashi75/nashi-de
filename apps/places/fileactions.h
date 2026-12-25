#pragma once

#include "fileconflicts.h"

#include <QByteArray>
#include <KConfigWatcher>
#include <QList>
#include <QMap>
#include <QObject>
#include <QSet>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <functional>
#include <optional>

class KJob;
class QDBusMessage;
namespace KIO { class CopyJob; }

class FileActions final : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QUrl home READ home CONSTANT)
    Q_PROPERTY(QUrl trashUrl READ trashUrl CONSTANT)
    Q_PROPERTY(QVariantList places READ places NOTIFY placesChanged)
    Q_PROPERTY(bool storageBusy READ storageBusy NOTIFY storageBusyChanged)
    Q_PROPERTY(bool autoMount READ autoMount WRITE setAutoMount NOTIFY autoMountChanged)
    Q_PROPERTY(bool canPaste READ canPaste NOTIFY clipboardChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool canStartTransfer READ canStartTransfer NOTIFY busyChanged)
    Q_PROPERTY(QVariantList transfers READ transfers NOTIFY transfersChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY undoChanged)
    Q_PROPERTY(FileConflicts *conflicts READ conflicts CONSTANT)

public:
    enum DeviceAction { MountDevice, UnmountDevice, EjectDevice };
    Q_ENUM(DeviceAction)

    explicit FileActions(QObject *parent = nullptr);

    QUrl home() const;
    QUrl trashUrl() const;
    QVariantList places() const;
    bool storageBusy() const;
    bool autoMount() const;
    void setAutoMount(bool enabled);
    void startAutoMountMonitor();
    bool canPaste() const;
    bool busy() const;
    bool canStartTransfer() const;
    QVariantList transfers() const;
    bool canUndo() const;
    FileConflicts *conflicts() const;

    Q_INVOKABLE void openFile(const QUrl &url);
    Q_INVOKABLE void manageDevice(const QString &udi, DeviceAction action);
    // Applications proposées par « Ouvrir avec… » : les compatibles d’abord
    Q_INVOKABLE QVariantList applicationsFor(const QUrl &url) const;
    Q_INVOKABLE void openWith(const QUrl &url, const QString &application, bool remember);
    Q_INVOKABLE void openTerminal(const QUrl &folder);
    Q_INVOKABLE void createFolder(const QUrl &folder, const QString &name);
    Q_INVOKABLE void createFile(const QUrl &folder, const QString &name);
    Q_INVOKABLE void rename(const QUrl &url, const QString &name);
    Q_INVOKABLE void trash(const QList<QUrl> &urls);
    Q_INVOKABLE void deletePermanently(const QList<QUrl> &urls);
    Q_INVOKABLE void restore(const QList<QUrl> &urls);
    Q_INVOKABLE void emptyTrash();
    // Ce que KIO en sait ; à relire après trashChanged
    Q_INVOKABLE static bool trashEmpty();
    Q_INVOKABLE void copyToClipboard(const QList<QUrl> &urls, bool cut);
    Q_INVOKABLE void paste(const QUrl &folder);
    Q_INVOKABLE void cancelTransfer(int id);
    Q_INVOKABLE void undo();
    Q_INVOKABLE bool isArchive(const QUrl &url) const;
    Q_INVOKABLE void extractArchive(const QUrl &url);
    Q_INVOKABLE void compress(const QList<QUrl> &urls);
    Q_INVOKABLE QByteArray uriList(const QList<QUrl> &urls) const;
    Q_INVOKABLE bool canDrop(const QList<QUrl> &urls, const QUrl &folder) const;
    Q_INVOKABLE bool drop(const QList<QUrl> &urls, const QUrl &folder, Qt::DropAction action);

signals:
    void placesChanged();
    void storageBusyChanged();
    void autoMountChanged();
    void deviceMounted(const QUrl &folder);
    void mountRemoved(const QUrl &folder);
    void trashChanged();
    void clipboardChanged();
    void busyChanged();
    void transfersChanged();
    void undoChanged();
    void failed(const QString &message);
    void finished(const QString &message);
    // Lieux s'en charge lui-même, avec la progression sous la rangée
    void archiveRequested(const QString &mode, const QList<QUrl> &urls);

private:
    void refreshPlaces();
    void readAutoMount();
    void autoMountNewDevices();
    void callStorage(const QString &path, const QString &interface, const QString &method,
                     std::function<void(const QDBusMessage &)> done, bool interactive = true);
    void ejectDevice(const QString &drive, const QString &method, QStringList volumes, const QString &name);
    void finishDeviceAction(const QString &error = {});
    void track(KJob *job, const QString &message);
    void reportResult(KJob *job, const QString &message);
    bool startTransfer(const QList<QUrl> &sources, const QUrl &folder, bool move,
                       std::optional<quint64> clipboardRevision = {});
    void performTransfer(int id, const QList<QUrl> &sources, const QUrl &folder, bool move,
                         std::optional<quint64> clipboardRevision);
    void removeTransfer(int id);
    bool transferOverlaps(const QList<QUrl> &sources, const QUrl &folder) const;
    void updateCutClipboard(const QList<QUrl> &sources, quint64 revision);
    void recordTransfer(KIO::CopyJob *job);
    void setJobDelegate(KJob *job) const;
    static bool validName(const QString &name);
    void rememberApplication(const QUrl &url, const QString &application);

    FileConflicts *m_conflicts;
    quint64 m_clipboardRevision = 0;
    bool m_busy = false;
    bool m_undoing = false;
    QVariantList m_places;
    bool m_storageBusy = false;
    bool m_autoMount = false;
    KConfigWatcher::Ptr m_configWatcher;
    QTimer m_newDeviceTimer;
    QSet<QString> m_newDevices;
    struct Transfer {
        KJob *job;
        QList<QUrl> paths;
        QString label;
    };
    int m_nextTransfer = 0;
    QMap<int, Transfer> m_transfers;
    QSet<quint64> m_nonReversible;
};
