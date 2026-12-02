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
    Q_PROPERTY(QVariantList places READ places CONSTANT)
    Q_PROPERTY(bool canPaste READ canPaste NOTIFY clipboardChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit FileActions(QObject *parent = nullptr);

    QUrl home() const;
    QVariantList places() const;
    bool canPaste() const;
    bool busy() const;

    Q_INVOKABLE void openFile(const QUrl &url);
    Q_INVOKABLE void openTerminal(const QUrl &folder);
    Q_INVOKABLE void createFolder(const QUrl &folder, const QString &name);
    Q_INVOKABLE void rename(const QUrl &url, const QString &name);
    Q_INVOKABLE void trash(const QList<QUrl> &urls);
    Q_INVOKABLE void copyToClipboard(const QList<QUrl> &urls, bool cut);
    Q_INVOKABLE void paste(const QUrl &folder);
    Q_INVOKABLE QByteArray uriList(const QList<QUrl> &urls) const;
    Q_INVOKABLE bool canDrop(const QList<QUrl> &urls, const QUrl &folder) const;
    Q_INVOKABLE bool drop(const QList<QUrl> &urls, const QUrl &folder, Qt::DropAction action);

signals:
    void clipboardChanged();
    void busyChanged();
    void failed(const QString &message);
    void finished(const QString &message);

private:
    void track(KJob *job, const QString &message);
    static bool validName(const QString &name);

    quint64 m_clipboardRevision = 0;
    bool m_busy = false;
};
