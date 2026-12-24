#pragma once

#include <QColor>
#include <QString>

#include <array>

// Les cinq accents de Nashi, au même endroit pour le bureau, le kit et les
// applications. « dark » est la couleur vive ; « light », la même assombrie
// pour rester lisible en texte sur fond clair (au moins 4,5:1).
namespace NashiAccents {

struct Accent
{
    QLatin1StringView id;
    QRgb dark;
    QRgb light;
};

inline constexpr std::array<Accent, 5> All {{
    { QLatin1StringView("pear"), 0xffe3c27e, 0xff8a6420 },
    { QLatin1StringView("sakura"), 0xfff3aec4, 0xffb0436c },
    { QLatin1StringView("yuzu"), 0xfff4e04d, 0xff7a6a00 },
    { QLatin1StringView("azure"), 0xff86c2f4, 0xff1d6aad },
    { QLatin1StringView("plum"), 0xffc48ad0, 0xff7b3a8c },
}};

inline constexpr QLatin1StringView Default = All[0].id;

// Une palette inconnue donne la poire
inline QColor color(const QString &id, bool dark = true)
{
    for (const Accent &accent : All) {
        if (accent.id == id)
            return QColor(dark ? accent.dark : accent.light);
    }
    return QColor(dark ? All[0].dark : All[0].light);
}

}
