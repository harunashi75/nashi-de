#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// Parcours de dossiers pour NFileDialog : lieux usuels, contenu d'un dossier
// (dossiers d'abord), chemins d'affichage.
class FileBrowser : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString homePath READ homePath CONSTANT)
    Q_PROPERTY(QVariantList places READ places CONSTANT)

public:
    explicit FileBrowser(QObject *parent = nullptr);

    QString homePath() const;
    QVariantList places() const;

    // { name, path, isDir } ; `patterns` (« *.zip »…) ne retient que les
    // fichiers correspondants, les dossiers restant toujours visibles
    Q_INVOKABLE QVariantList entries(const QString &folder, const QString &filter, bool showHidden,
                                     const QStringList &patterns = {}) const;
    Q_INVOKABLE QString parentFolder(const QString &path) const;
    Q_INVOKABLE bool isDir(const QString &path) const;
    Q_INVOKABLE bool exists(const QString &path) const;
    Q_INVOKABLE QString join(const QString &folder, const QString &name) const;
    Q_INVOKABLE QUrl fileUrl(const QString &path) const;
    Q_INVOKABLE QString displayPath(const QString &path) const;
};
