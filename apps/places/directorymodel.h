#pragma once

#include <KCoreDirLister>
#include <QAbstractListModel>
#include <QCache>
#include <QDateTime>
#include <QFileSystemModel>
#include <QHash>
#include <QImage>
#include <QSet>
#include <QTimer>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace KIO {
class PreviewJob;
}

class DirectoryModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QUrl folder READ folder NOTIFY locationChanged)
    Q_PROPERTY(QString path READ path NOTIFY locationChanged)
    Q_PROPERTY(QString title READ title NOTIFY locationChanged)
    Q_PROPERTY(bool inTrash READ inTrash NOTIFY locationChanged)
    Q_PROPERTY(bool local READ local NOTIFY locationChanged)
    Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY locationChanged)
    Q_PROPERTY(bool canGoForward READ canGoForward NOTIFY locationChanged)
    Q_PROPERTY(bool canGoUp READ canGoUp NOTIFY locationChanged)
    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY searchChanged)
    Q_PROPERTY(bool showHidden READ showHidden WRITE setShowHidden NOTIFY showHiddenChanged)
    // Le dossier local montre au moins une image : les rangées gardent alors
    // toutes la place d'une vignette, pour que les noms restent alignés
    Q_PROPERTY(bool hasPictures READ hasPictures NOTIFY picturesChanged)
    Q_PROPERTY(SortColumn sortColumn READ sortColumn NOTIFY sortChanged)
    Q_PROPERTY(bool sortDescending READ sortDescending NOTIFY sortChanged)

public:
    enum SortColumn { Name, Size, Modified, Type };
    Q_ENUM(SortColumn)

    explicit DirectoryModel(QObject *parent = nullptr);
    ~DirectoryModel() override;

    QUrl folder() const;
    QString path() const;
    QString title() const;
    bool inTrash() const;
    bool local() const;
    bool canGoBack() const;
    bool canGoForward() const;
    bool canGoUp() const;
    QString search() const;
    void setSearch(const QString &text);
    bool showHidden() const;
    bool hasPictures() const;
    void setShowHidden(bool show);
    SortColumn sortColumn() const;
    bool sortDescending() const;

    Q_INVOKABLE bool openFolder(const QUrl &url);
    Q_INVOKABLE bool openPath(const QString &text);
    Q_INVOKABLE void goBack();
    Q_INVOKABLE void goForward();
    Q_INVOKABLE void goUp();
    Q_INVOKABLE void reload();
    Q_INVOKABLE void forgetMount(const QUrl &mount, const QUrl &fallback);
    // Pour la vue Orbite : les premiers dossiers, puis les fichiers du plus
    // récent au plus ancien ; { url, name, directory, modified (ms) }
    Q_INVOKABLE QVariantList stars(int folders, int files) const;
    Q_INVOKABLE QUrl urlAt(int row) const;
    Q_INVOKABLE QString nameAt(int row) const;
    Q_INVOKABLE int rowForUrl(const QUrl &url) const;
    Q_INVOKABLE void sortBy(SortColumn column, bool descending);
    Q_INVOKABLE void requestPreview(const QUrl &url);
    Q_INVOKABLE void cancelPreviewRequest(const QUrl &url);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

signals:
    void locationChanged();
    void searchChanged();
    void showHiddenChanged();
    void picturesChanged();
    void sortChanged();
    void failed(const QString &message);

private:
    struct Entry {
        QUrl url;
        QString name;
        bool directory;
        QString icon;
        qint64 bytes;
        QDateTime modified;

        bool operator==(const Entry &other) const;
    };

    struct Preview {
        qint64 bytes;
        QDateTime modified;
        QImage image;

        bool matches(const Entry &entry) const;
    };

    static bool readableDirectory(const QString &path);
    void applyLocation(const QUrl &folder);
    void goToHistory(int index);
    void refresh();
    void startPreviews();
    void clearPreviews();
    void storePreview(const QUrl &url, const QImage &image);

    QFileSystemModel m_files;
    KCoreDirLister m_lister;
    QList<Entry> m_entries;
    bool m_hasPictures = false;
    QHash<QUrl, int> m_rows;
    QTimer m_refresh;
    QUrl m_folder;
    QString m_search;
    QString m_searchKey;
    QList<QUrl> m_history;
    int m_position = -1;
    SortColumn m_sortColumn = Name;
    bool m_sortDescending = false;
    QTimer m_previewDelay;
    QSet<QUrl> m_pendingPreviews;
    QHash<QUrl, Preview> m_previewInFlight;
    QCache<QUrl, Preview> m_previews{128};
    KIO::PreviewJob *m_previewJob = nullptr;
};
