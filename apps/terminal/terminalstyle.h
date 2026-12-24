#pragma once

// L'apparence du terminal : feuille de style aux couleurs du thème Nashi et
// petits outils partagés par la fenêtre, son menu et ses dialogues.

#include <QColor>
#include <QPixmap>
#include <QString>

class QDialog;
class QWidget;

namespace TerminalStyle {

// Couleur d'accent de la palette du thème (« pear », « sakura »…)
QString accent(const QString &palette);

QString styleSheet(bool dark, const QString &accent);

// La surface de la fenêtre, avec ses étoiles
QWidget *skySurface(QWidget *parent);
void paintSky(QWidget *surface, bool dark, const QString &accent);

// Pictogramme SVG blanc recoloré (barre de titre)
QPixmap tintedGlyph(const QString &path, const QColor &color, int size, qreal ratio);

// Relit la feuille de style après un changement de nom ou de propriété
void restyle(QWidget *widget);

// Fenêtre sans décoration du système, comme la fenêtre principale. Le fond
// arrondi est un panneau à part : une fenêtre translucide n'en peint pas.
void frameless(QDialog &dialog);

}
