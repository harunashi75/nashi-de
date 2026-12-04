#pragma once

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class KJob;

class FileActions final : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QUrl home READ home CONSTANT)
    Q_PROPERTY(QUrl trashUrl READ trashUrl CONSTANT)
    Q_PROPERTY(QVariantList places READ places NOTIFY placesChanged)
    Q_PROPERTY(bool canPaste READ canPaste NOTIFY clipboardChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString transferLabel READ transferLabel NOTIFY transferChanged)
    Q_PROPERTY(int transferPercent READ transferPercent NOTIFY transferChanged)
    Q_PROPERTY(bool transferCancellable READ transferCancellable NOTIFY transferChanged)

public:
    explicit FileActions(QObject *parent = nullptr);

    QUrl home() const;
    QUrl trashUrl() const;
    QVariantList places() const;
    bool canPaste() const;
    bool busy() const;
    QString transferLabel() const;
    int transferPercent() const;
    bool transferCancellable() const;

    Q_INVOKABLE void openFile(const QUrl &url);
    // Applications proposées par « Ouvrir avec… » : les compatibles d’abord
    Q_INVOKABLE QVariantList applicationsFor(const QUrl &url) const;
    Q_INVOKABLE void openWith(const QUrl &url, const QString &application, bool remember);
    Q_INVOKABLE void openTerminal(const QUrl &folder);
    Q_INVOKABLE void createFolder(const QUrl &folder, const QString &name);
    Q_INVOKABLE void createFile(const QUrl &folder, const QString &name);
    Q_INVOKABLE void rename(const QUrl &url, const QString &name);
    Q_INVOKABLE void trash(const QList<QUrl> &urls);
    Q_INVOKABLE void restore(const QList<QUrl> &urls);
    Q_INVOKABLE void emptyTrash();
    Q_INVOKABLE void copyToClipboard(const QList<QUrl> &urls, bool cut);
    Q_INVOKABLE void paste(const QUrl &folder);
    Q_INVOKABLE void cancelTransfer();
    Q_INVOKABLE QByteArray uriList(const QList<QUrl> &urls) const;
    Q_INVOKABLE bool canDrop(const QList<QUrl> &urls, const QUrl &folder) const;
    Q_INVOKABLE bool drop(const QList<QUrl> &urls, const QUrl &folder, Qt::DropAction action);

signals:
    void placesChanged();
    void trashChanged();
    void clipboardChanged();
    void busyChanged();
    void transferChanged();
    void failed(const QString &message);
    void finished(const QString &message);

private:
    void refreshPlaces();
    void track(KJob *job, const QString &message);
    void trackTransfer(KJob *job, bool move);
    static bool validName(const QString &name);
    void rememberApplication(const QUrl &url, const QString &application);

    quint64 m_clipboardRevision = 0;
    bool m_busy = false;
    QVariantList m_places;
    KJob *m_transfer = nullptr;
    QString m_transferLabel;
};
