#include "imageio.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QStringList>

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace ImageIo {

namespace {

// Multiple de 4 Kio : valable aussi pour une lecture en O_DIRECT
constexpr size_t ChunkSize = 4 * 1024 * 1024;
constexpr qint64 SyncEvery = 64 * 1024 * 1024;

struct Buffer
{
    void *data = nullptr;

    explicit Buffer(size_t size)
    {
        if (posix_memalign(&data, 4096, size) != 0)
            data = nullptr;
    }
    ~Buffer() { free(data); }
    Buffer(const Buffer &) = delete;
    Buffer &operator=(const Buffer &) = delete;
    char *bytes() const { return static_cast<char *>(data); }
};

struct Descriptor
{
    int fd = -1;

    explicit Descriptor(int value) : fd(value) {}
    ~Descriptor()
    {
        if (fd >= 0)
            ::close(fd);
    }
    Descriptor(const Descriptor &) = delete;
    Descriptor &operator=(const Descriptor &) = delete;
};

QString errnoText(const QString &what)
{
    return QCoreApplication::translate("ImageIo", "%1 : %2").arg(what, QString::fromLocal8Bit(strerror(errno)));
}

// Lit jusqu'à `size` octets ; moins seulement en fin de fichier
ssize_t readFully(int fd, char *buffer, size_t size)
{
    size_t total = 0;
    while (total < size) {
        const ssize_t count = ::read(fd, buffer + total, size - total);
        if (count < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (count == 0)
            break;
        total += size_t(count);
    }
    return ssize_t(total);
}

bool writeFully(int fd, const char *buffer, size_t size)
{
    size_t total = 0;
    while (total < size) {
        const ssize_t count = ::write(fd, buffer + total, size - total);
        if (count < 0) {
            if (errno == EINTR)
                continue;
            return false;
        }
        total += size_t(count);
    }
    return true;
}

QString trimmedText(const QByteArray &bytes)
{
    const qsizetype end = bytes.indexOf('\0');
    return QString::fromLatin1(end < 0 ? bytes : bytes.left(end)).trimmed();
}

} // namespace

QVariantMap inspect(const QString &path)
{
    QVariantMap info;
    const QFileInfo file(path);
    info.insert(QStringLiteral("path"), file.absoluteFilePath());
    info.insert(QStringLiteral("name"), file.fileName());
    info.insert(QStringLiteral("size"), qint64(file.size()));
    info.insert(QStringLiteral("kind"), QStringLiteral("image"));
    info.insert(QStringLiteral("label"), QString());
    info.insert(QStringLiteral("hybrid"), false);
    info.insert(QStringLiteral("valid"), false);
    info.insert(QStringLiteral("warning"), QString());

    if (!file.isFile() || !file.isReadable()) {
        info.insert(QStringLiteral("warning"), QCoreApplication::translate("ImageIo", "Ce fichier ne peut pas être lu."));
        return info;
    }
    if (file.size() < 512) {
        info.insert(QStringLiteral("warning"), QCoreApplication::translate("ImageIo", "Ce fichier est trop petit pour être une image disque."));
        return info;
    }

    Descriptor source(::open(file.absoluteFilePath().toLocal8Bit().constData(), O_RDONLY | O_CLOEXEC));
    if (source.fd < 0) {
        info.insert(QStringLiteral("warning"), QCoreApplication::translate("ImageIo", "Ce fichier ne peut pas être lu."));
        return info;
    }
    char head[0x8800] = {};
    const ssize_t count = readFully(source.fd, head, sizeof head);
    const QByteArray bytes(head, count > 0 ? count : 0);

    // Archives compressées : l'image doit être décompressée avant
    static const QList<QByteArray> packed = {
        QByteArray::fromHex("1f8b"), QByteArray::fromHex("fd377a585a00"),
        QByteArray::fromHex("28b52ffd"), QByteArray("PK\x03\x04", 4), QByteArray("BZh"),
    };
    for (const QByteArray &magic : packed) {
        if (bytes.startsWith(magic)) {
            info.insert(QStringLiteral("warning"),
                QCoreApplication::translate("ImageIo", "Cette image est compressée : décompressez-la avant de l'écrire."));
            return info;
        }
    }

    const bool bootSector = bytes.size() >= 512 && quint8(bytes[510]) == 0x55 && quint8(bytes[511]) == 0xAA;
    const bool iso = bytes.size() >= 0x8006 && bytes.mid(0x8001, 5) == "CD001";
    info.insert(QStringLiteral("valid"), true);
    info.insert(QStringLiteral("hybrid"), bootSector);
    if (iso) {
        info.insert(QStringLiteral("kind"), QStringLiteral("iso"));
        info.insert(QStringLiteral("label"), trimmedText(bytes.mid(0x8028, 32)));
        if (!bootSector) {
            info.insert(QStringLiteral("warning"),
                QCoreApplication::translate("ImageIo", "Cette ISO n'est pas hybride : copiée telle quelle, la clé risque de ne pas démarrer (c'est le cas des ISO de Windows)."));
        }
    } else if (!bootSector) {
        info.insert(QStringLiteral("warning"),
            QCoreApplication::translate("ImageIo", "Aucun secteur de démarrage trouvé : vérifiez que c'est bien une image disque."));
    }
    return info;
}

Result write(const QString &source, int fd, const std::atomic_bool &cancel, const Progress &progress)
{
    Result result;
    Descriptor input(::open(source.toLocal8Bit().constData(), O_RDONLY | O_CLOEXEC));
    if (input.fd < 0) {
        result.error = errnoText(QCoreApplication::translate("ImageIo", "Lecture de l'image impossible"));
        return result;
    }
    Buffer buffer(ChunkSize);
    if (!buffer.data) {
        result.error = QCoreApplication::translate("ImageIo", "Mémoire insuffisante.");
        return result;
    }

    qint64 written = 0;
    qint64 sinceSync = 0;
    for (;;) {
        if (cancel.load()) {
            result.cancelled = true;
            result.bytes = written;
            return result;
        }
        const ssize_t count = readFully(input.fd, buffer.bytes(), ChunkSize);
        if (count < 0) {
            result.error = errnoText(QCoreApplication::translate("ImageIo", "Lecture de l'image impossible"));
            return result;
        }
        if (count == 0)
            break;
        if (!writeFully(fd, buffer.bytes(), size_t(count))) {
            result.error = errno == ENOSPC
                ? QCoreApplication::translate("ImageIo", "La clé est trop petite pour cette image.")
                : errnoText(QCoreApplication::translate("ImageIo", "Écriture impossible"));
            return result;
        }
        written += count;
        sinceSync += count;
        // Sans cela, le cache avalerait tout et la barre sauterait à 100 %
        if (sinceSync >= SyncEvery) {
            if (::fdatasync(fd) != 0 && errno != EINVAL) {
                result.error = errnoText(QCoreApplication::translate("ImageIo", "Écriture impossible"));
                return result;
            }
            sinceSync = 0;
        }
        if (progress)
            progress(written);
    }

    if (::fdatasync(fd) != 0 && errno != EINVAL) {
        result.error = errnoText(QCoreApplication::translate("ImageIo", "Écriture impossible"));
        return result;
    }
    result.ok = true;
    result.bytes = written;
    return result;
}

Result verify(const QString &source, int fd, const std::atomic_bool &cancel, const Progress &progress)
{
    Result result;
    Descriptor input(::open(source.toLocal8Bit().constData(), O_RDONLY | O_CLOEXEC));
    if (input.fd < 0) {
        result.error = errnoText(QCoreApplication::translate("ImageIo", "Lecture de l'image impossible"));
        return result;
    }
    if (::lseek(fd, 0, SEEK_SET) < 0 && errno != ESPIPE) {
        result.error = errnoText(QCoreApplication::translate("ImageIo", "Relecture impossible"));
        return result;
    }
    Buffer expected(ChunkSize);
    Buffer actual(ChunkSize);
    if (!expected.data || !actual.data) {
        result.error = QCoreApplication::translate("ImageIo", "Mémoire insuffisante.");
        return result;
    }

    qint64 checked = 0;
    for (;;) {
        if (cancel.load()) {
            result.cancelled = true;
            result.bytes = checked;
            return result;
        }
        const ssize_t count = readFully(input.fd, expected.bytes(), ChunkSize);
        if (count < 0) {
            result.error = errnoText(QCoreApplication::translate("ImageIo", "Lecture de l'image impossible"));
            return result;
        }
        if (count == 0)
            break;
        // Une lecture directe porte sur des multiples de 4 Kio ; l'excédent
        // en fin d'image vient du support lui-même et n'est pas comparé
        const size_t span = (size_t(count) + 4095) & ~size_t(4095);
        const ssize_t got = readFully(fd, actual.bytes(), span);
        if (got < 0) {
            result.error = errnoText(QCoreApplication::translate("ImageIo", "Relecture impossible"));
            return result;
        }
        if (got < count || memcmp(expected.bytes(), actual.bytes(), size_t(count)) != 0) {
            result.error = QCoreApplication::translate("ImageIo", "La clé ne contient pas les mêmes données que l'image : l'écriture a échoué (clé défectueuse ?).");
            result.bytes = checked;
            return result;
        }
        checked += count;
        if (progress)
            progress(checked);
    }
    result.ok = true;
    result.bytes = checked;
    return result;
}

} // namespace ImageIo
