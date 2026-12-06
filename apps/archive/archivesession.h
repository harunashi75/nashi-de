#pragma once

#include "archivebackend.h"

#include <QObject>
#include <QStringList>
#include <QUrl>
#include <QVariantList>

#include <QTimer>

#include <atomic>
#include <functional>
#include <memory>

// État de la fenêtre Nashi Archive : l'archive ouverte et son dossier
// courant, les fichiers rassemblés pour une nouvelle archive, et l'opération
// en cours (extraction ou création), menée hors de l'interface.
class ArchiveSession : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString archivePath READ archivePath NOTIFY archiveChanged)
    Q_PROPERTY(QString archiveName READ archiveName NOTIFY archiveChanged)
    Q_PROPERTY(bool hasArchive READ hasArchive NOTIFY archiveChanged)
    Q_PROPERTY(QString folder READ folder NOTIFY folderChanged)
    Q_PROPERTY(QVariantList rows READ rows NOTIFY folderChanged)
    Q_PROPERTY(int fileCount READ fileCount NOTIFY archiveChanged)
    Q_PROPERTY(qint64 totalSize READ totalSize NOTIFY archiveChanged)
    Q_PROPERTY(bool needsPassword READ needsPassword NOTIFY passwordChanged)
    Q_PROPERTY(QStringList staged READ staged NOTIFY stagedChanged)
    Q_PROPERTY(QVariantList formats READ formats CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString busyText READ busyText NOTIFY busyChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)

public:
    explicit ArchiveSession(QObject *parent = nullptr);
    ~ArchiveSession() override;

    QString archivePath() const { return m_path; }
    QString archiveName() const;
    bool hasArchive() const { return !m_path.isEmpty(); }
    QString folder() const { return m_folder; }
    QVariantList rows() const { return m_rows; }
    int fileCount() const { return m_fileCount; }
    qint64 totalSize() const { return m_totalSize; }
    bool needsPassword() const { return m_needsPassword; }
    QStringList staged() const { return m_staged; }
    QVariantList formats() const;
    bool busy() const { return m_busy; }
    QString busyText() const { return m_busyText; }
    double progress() const { return m_progress; }

    // Ouvre une archive ; mot de passe vide pour la première tentative
    Q_INVOKABLE void open(const QUrl &url, const QString &password = {});
    Q_INVOKABLE void retryWithPassword(const QString &password);
    Q_INVOKABLE void closeArchive();
    Q_INVOKABLE void enter(const QString &folder);
    Q_INVOKABLE void up();

    // `paths` vide : tout. Une extraction complète va dans un sous-dossier
    // portant le nom de l'archive si `subfolder` ; sinon dans `destination`.
    Q_INVOKABLE void extract(const QUrl &destination, const QStringList &paths = {}, bool subfolder = false);
    // Dans le dossier de l'archive, sous-dossier compris : sans question
    Q_INVOKABLE void extractHere();

    Q_INVOKABLE void stage(const QList<QUrl> &urls);
    Q_INVOKABLE void unstage(int index);
    Q_INVOKABLE void clearStaged();
    Q_INVOKABLE void createArchive(const QUrl &folder, const QString &name, const QString &format);
    Q_INVOKABLE QString suggestedName() const;
    Q_INVOKABLE void cancel();

    Q_INVOKABLE static QString sizeText(qint64 bytes);
    Q_INVOKABLE static QUrl fileUrl(const QString &path);
    Q_INVOKABLE static bool looksLikeArchive(const QUrl &url);

    // Pour les tests : attend la fin de l'opération en cours
    bool waitIdle(int msecs = 10000);

signals:
    void archiveChanged();
    void folderChanged();
    void passwordChanged();
    void stagedChanged();
    void busyChanged();
    void progressChanged();
    void failed(const QString &message);
    void passwordRequested();
    void done(const QString &message, const QUrl &folder);

private:
    template<typename T>
    void inBackground(std::function<T(const std::atomic_bool *)> work, std::function<void(T)> then);
    void begin(const QString &text);
    void finish();
    void apply(const ArchiveBackend::Listing &listing);
    void rebuildRows();

    QString m_path;
    QString m_password;
    QList<ArchiveBackend::Entry> m_entries;
    QString m_folder;
    QVariantList m_rows;
    int m_fileCount = 0;
    qint64 m_totalSize = 0;
    bool m_needsPassword = false;
    QUrl m_pendingOpen;
    std::function<void(const QString &)> m_retry;
    QStringList m_staged;
    bool m_busy = false;
    QString m_busyText;
    double m_progress = -1;
    std::shared_ptr<std::atomic<qint64>> m_expected = std::make_shared<std::atomic<qint64>>(0);
    QTimer *m_ticker = nullptr;
    std::shared_ptr<std::atomic_bool> m_cancel = std::make_shared<std::atomic_bool>(false);
    std::shared_ptr<std::atomic<qint64>> m_done = std::make_shared<std::atomic<qint64>>(0);
};
