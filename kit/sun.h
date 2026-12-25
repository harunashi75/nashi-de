#pragma once

#include <QDateTime>

#include <algorithm>
#include <cmath>

// Où est le soleil : sa hauteur, et le chemin parcouru dans le jour ou dans
// la nuit. Avec une ville, c'est le vrai ; sans ville, une courbe entre
// l'heure du clair et celle du sombre (Réglages › Apparence).
namespace NashiSun {

struct Position {
    double height = -90; // degrés au-dessus de l'horizon
    double progress = 0; // de 0 à 1, du lever au coucher, ou du coucher au lever
    bool up = false;
};

// Le bord du soleil passe l'horizon un peu avant son centre (réfraction)
inline constexpr double Horizon = -0.833;

// Formules courtes de l'Astronomical Almanac : à une minute près
inline Position at(const QDateTime &when, double latitude, double longitude)
{
    constexpr double rad = 3.14159265358979323846 / 180;
    const double days = double(when.toMSecsSinceEpoch()) / 86400000.0 - 10957.5; // depuis J2000
    const double anomaly = (357.529 + 0.98560028 * days) * rad;
    const double ecliptic = (280.459 + 0.98564736 * days + 1.915 * std::sin(anomaly) + 0.020 * std::sin(2 * anomaly)) * rad;
    const double tilt = 23.439 * rad;
    const double ascension = std::atan2(std::cos(tilt) * std::sin(ecliptic), std::cos(ecliptic)) / rad;
    const double declination = std::asin(std::sin(tilt) * std::sin(ecliptic));
    const double sidereal = (18.697374558 + 24.06570982441908 * days) * 15;
    // Angle horaire, de -180 à 180 : 0 à midi solaire
    const double angle = std::remainder(sidereal + longitude - ascension, 360.0);

    const double lat = std::clamp(latitude, -89.9, 89.9) * rad;
    const double sines = std::sin(lat) * std::sin(declination), cosines = std::cos(lat) * std::cos(declination);
    Position sun;
    sun.height = std::asin(std::clamp(sines + cosines * std::cos(angle * rad), -1.0, 1.0)) / rad;
    sun.up = sun.height > Horizon;
    // L'angle du coucher ; 0 ou 180 quand il ne se lève ou ne se couche pas
    const double half = std::acos(std::clamp((std::sin(Horizon * rad) - sines) / cosines, -1.0, 1.0)) / rad;
    const double span = sun.up ? 2 * half : 360 - 2 * half;
    const double walked = sun.up ? angle + half : (angle < 0 ? angle + 360 : angle) - half;
    sun.progress = span > 0 ? std::clamp(walked / span, 0.0, 1.0) : 0.5;
    return sun;
}

inline Position byHours(const QTime &time, int lightHour, int darkHour)
{
    const double hour = time.msecsSinceStartOfDay() / 3600000.0;
    const double day = (darkHour - lightHour + 24) % 24;
    const double since = std::fmod(hour - lightHour + 24, 24.0);
    Position sun;
    sun.up = since < day;
    sun.progress = sun.up ? since / day : (since - day) / (24 - day);
    const double arc = std::sin(3.14159265358979323846 * sun.progress);
    sun.height = sun.up ? 40 * arc : -30 * arc;
    return sun;
}

}
