#pragma once

#include <QList>
#include <QString>

// Une page au format libre OpenDocument (.odt), celui de LibreOffice : des
// blocs (titre, sous-titre, paragraphe, point de liste), du gras et de
// l'italique. Rien d'autre : ce que le fichier porte en plus ne se montre
// pas, et le fichier n'est alors pas récrit (« complete » faux).
namespace Odt {

struct Run {
    QString text;
    bool bold = false;
    bool italic = false;
};

struct Block {
    enum Kind { Paragraph, Title, Heading, Item };
    Kind kind = Paragraph;
    QList<Run> runs;

    QString text() const
    {
        QString all;
        for (const Run &run : runs)
            all += run.text;
        return all;
    }
};

struct Text {
    QList<Block> blocks;
    // Écrit par Nashi : le récrire ne fait rien perdre
    bool ours = false;
    // Faux : une image, un tableau, une note… ou trop grand : on ne le récrit pas
    bool complete = true;
};

constexpr int MaxBlocks = 20000;

bool read(const QString &path, Text &text);
bool write(const QString &path, const Text &text);

}
