#pragma once

#include <QString>
#include <QStringList>

// Lecture et écriture des fichiers de Nashi Editor, sans interface :
// partagé avec les tests.
namespace EditorIO {

// Au-delà, le fichier n'est pas ouvert
constexpr qint64 MaxFileSize = 32 * 1024 * 1024;

struct TextFile
{
    QString text;
    // Vide si la lecture a réussi
    QString error;
    // « UTF-8 », « UTF-8 BOM », « UTF-16LE », « UTF-16BE » ou « ISO-8859-1 »
    QString encoding = QStringLiteral("UTF-8");
    // Fins de ligne Windows : rétablies à l'écriture
    bool crlf = false;
    // Date de modification en ms, -1 si le fichier n'existe pas
    qint64 modified = -1;
};

// Le texte rendu n'utilise que « \n »
TextFile read(const QString &path);

struct WriteResult
{
    QString error;
    // Peut passer à UTF-8 si l'encodage d'origine ne suffit plus
    QString encoding;
    qint64 modified = -1;
};

// Écriture atomique : le fichier n'est jamais laissé à moitié écrit
WriteResult write(const QString &path, const QString &text, const QString &encoding, bool crlf);

qint64 modifiedTime(const QString &path);

// Langage déduit du nom de fichier, « Texte » si inconnu
QString languageFor(const QString &fileName);
QStringList languages();

} // namespace EditorIO
