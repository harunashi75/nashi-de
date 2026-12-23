#pragma once

#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>

#include <atomic>
#include <functional>

// Lecture, extraction et création d'archives par libarchive : zip, tar
// (gz, bz2, xz, zst), 7z, rar (lecture seule), iso, cpio… Toutes les
// fonctions bloquent : l'appelant les lance hors de l'interface.
namespace ArchiveBackend
{
struct Entry {
    QString path; // relatif, séparé par « / », sans « / » final
    qint64 size = 0;
    bool isDir = false;
    bool encrypted = false;
    QDateTime modified;
};

struct Listing {
    QList<Entry> entries;
    QString error;
    bool needsPassword = false;
};

struct Outcome {
    QString error;
    bool needsPassword = false;
    int written = 0;
    int skipped = 0; // déjà présents : jamais écrasés
    bool cancelled = false;
};

// Octets traités jusqu'ici
using Progress = std::function<void(qint64)>;

Listing list(const QString &archive, const QString &password = {});

// Extrait tout, ou seulement les chemins de `only` (et leur contenu pour
// un dossier). `destination` doit exister.
Outcome extract(const QString &archive, const QString &destination, const QStringList &only = {},
                const QString &password = {}, const std::atomic_bool *cancel = nullptr,
                const Progress &progress = {});

// Crée `output` ; le format suit l'extension (voir formats()). Chaque source
// est stockée avec son nom, sous son dossier parent.
Outcome create(const QString &output, const QStringList &sources, const std::atomic_bool *cancel = nullptr,
               const Progress &progress = {});

struct Format {
    QString id;        // « zip », « tar.gz »…
    QString label;     // pour la liste de choix
    QString extension; // avec le point
};
QList<Format> formats();

// Nom sans l'extension d'archive : « photos.tar.gz » → « photos »
QString baseName(const QString &fileName);
bool isArchiveName(const QString &fileName);

// Chemin « a/../b » ou absolu : refusé à l'extraction
bool isUnsafePath(const QString &path);
}
