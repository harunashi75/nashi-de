#pragma once

#include <QAbstractListModel>
#include <QFileSystemModel>
#include <QTimer>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

class DirectoryModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QUrl folder READ folder NOTIFY locationChanged)
    Q_PROPERTY(QString path READ path NOTIFY locationChanged)
    Q_PROPERTY(QString title READ title NOTIFY locationChanged)
    Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY locationChanged)
    Q_PROPERTY(bool canGoForward READ canGoForward NOTIFY locationChanged)
    Q_PROPERTY(bool canGoUp READ canGoUp NOTIFY locationChanged)
    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY searchChanged)
    Q_PROPERTY(bool showHidden READ showHidden WRITE setShowHidden NOTIFY showHiddenChanged)

public:
    explicit DirectoryModel(QObject *parent = nullptr);

    QUrl folder() const;
    QString path() const;
    QString title() const;
    bool canGoBack() const;
    bool canGoForward() const;
    bool canGoUp() const;
    QString search() const;
    void setSearch(const QString &text);
    bool showHidden() const;
    void setShowHidden(bool show);

    Q_INVOKABLE bool openFolder(const QUrl &url);
    Q_INVOKABLE bool openPath(const QString &text);
    Q_INVOKABLE void goBack();
    Q_INVOKABLE void goForward();
    Q_INVOKABLE void goUp();
    Q_INVOKABLE void reload();
    Q_INVOKABLE QUrl urlAt(int row) const;
    Q_INVOKABLE QString nameAt(int row) const;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

signals:
    void locationChanged();
    void searchChanged();
    void showHiddenChanged();
    void failed(const QString &message);

private:
    static bool readableDirectory(const QString &path);
    void applyLocation(const QString &path);
    void goToHistory(int index);
    void refresh();

    QFileSystemModel m_files;
    QFileInfoList m_entries;
    QTimer m_refresh;
    QString m_path;
    QString m_search;
    QString m_searchKey;
    QStringList m_history;
    int m_position = -1;
};
