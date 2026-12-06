#pragma once

#include <QString>
#include <QVariantMap>

#include <atomic>
#include <functional>

// Lecture et écriture brutes d'une image disque sur un périphérique ouvert.
// Sans D-Bus ni Qt Quick : les tests l'essaient sur de simples fichiers.
namespace ImageIo {

struct Result
{
    bool ok = false;
    bool cancelled = false;
    QString error;
    qint64 bytes = 0;
};

// Octets traités depuis le début de l'étape
using Progress = std::function<void(qint64 done)>;

// Ce que l'on sait d'un fichier image avant de l'écrire. Clés : path, name,
// size, kind (« iso » ou « image »), label, hybrid, valid, warning.
QVariantMap inspect(const QString &path);

// Copie `source` sur le descripteur `fd` (au début du périphérique) puis le
// vide sur le support. Ne ferme pas `fd`.
Result write(const QString &source, int fd, const std::atomic_bool &cancel, const Progress &progress);

// Relit `fd` depuis le début et le compare à `source` octet par octet
Result verify(const QString &source, int fd, const std::atomic_bool &cancel, const Progress &progress);

} // namespace ImageIo
