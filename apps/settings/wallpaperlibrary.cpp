#include "wallpaperlibrary.h"

#include <QDir>
#include <QFileInfo>
#include <QImageReader>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QStandardPaths>

namespace
{
const QStringList ImageFilters {
    QStringLiteral("*.png"), QStringLiteral("*.jpg"), QStringLiteral("*.jpeg"),
    QStringLiteral("*.webp"), QStringLiteral("*.avif"), QStringLiteral("*.jxl"),
};

// Nom d'un paquet KDE (metadata.json : KPlugin.Name)
QString packageName(const QDir &package)
{
    QFile file(package.filePath(QStringLiteral("metadata.json")));

    if (file.open(QIODevice::ReadOnly)) {
        const QJsonObject plugin = QJsonDocument::fromJson(file.readAll())
                                       .object()
                                       .value(QStringLiteral("KPlugin"))
                                       .toObject();
        const QString name = plugin.value(QStringLiteral("Name")).toString();

        if (!name.isEmpty())
            return name;
    }

    return package.dirName();
}

// Un paquet propose plusieurs tailles (« 1920x1080.png »…) : on prend
// la plus grande image en paysage, sans dépasser le 5K.
QString bestPackageImage(const QDir &package)
{
    const QDir images(package.filePath(QStringLiteral("contents/images")));

    QString best;
    qint64 bestArea = 0;

    for (const QFileInfo &file : images.entryInfoList(ImageFilters, QDir::Files)) {
        const QStringList size = file.completeBaseName().split(QLatin1Char('x'));

        if (size.size() != 2)
            continue;

        const int w = size.at(0).toInt();
        const int h = size.at(1).toInt();
        const qint64 area = qint64(w) * h;

        if (w >= h && w <= 5120 && area > bestArea) {
            best = file.absoluteFilePath();
            bestArea = area;
        }
    }

    // Aucun nom de la forme LxH : la première image
    if (best.isEmpty()) {
        const QFileInfoList all = images.entryInfoList(ImageFilters, QDir::Files);

        if (!all.isEmpty())
            best = all.first().absoluteFilePath();
    }

    return best;
}
}

WallpaperLibrary::WallpaperLibrary(QObject *parent)
    : QObject(parent)
{
    reload();
}

QVariantList WallpaperLibrary::images() const
{
    return m_images;
}

void WallpaperLibrary::reload()
{
    QVariantList images;
    QSet<QString> seen;

    auto add = [&images, &seen](const QString &path, const QString &name)
    {
        if (path.isEmpty() || seen.contains(path))
            return;

        seen.insert(path);
        images.append(QVariantMap {
            { QStringLiteral("path"), path },
            { QStringLiteral("name"), name },
        });
    };

    // Paquets de fonds d'écran KDE
    const QStringList packageRoots = QStandardPaths::locateAll(
        QStandardPaths::GenericDataLocation,
        QStringLiteral("wallpapers"),
        QStandardPaths::LocateDirectory
    );

    for (const QString &root : packageRoots) {
        const QDir rootDir(root);

        for (const QString &entry : rootDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
            const QDir package(rootDir.filePath(entry));
            add(bestPackageImage(package), packageName(package));
        }

        // Images posées directement dans le dossier
        for (const QFileInfo &file : rootDir.entryInfoList(ImageFilters, QDir::Files))
            add(file.absoluteFilePath(), file.completeBaseName());
    }

    // Images de l'utilisateur
    const QString pictures =
        QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);

    for (const QString &dirPath : { pictures + QStringLiteral("/Wallpapers"), pictures }) {
        const QDir dir(dirPath);
        const QFileInfoList files =
            dir.entryInfoList(ImageFilters, QDir::Files, QDir::Time);

        // Les 24 plus récentes : un dossier Images peut être énorme
        for (int i = 0; i < files.size() && i < 24; ++i)
            add(files.at(i).absoluteFilePath(), files.at(i).completeBaseName());
    }

    if (images != m_images) {
        m_images = images;
        emit imagesChanged();
    }
}
