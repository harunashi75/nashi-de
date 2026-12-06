#pragma once

class QCoreApplication;
class QString;

namespace Nashi {

// Charge les traductions selon la langue du système : celles de Qt
// (dialogues standard), celles de NashiKit, puis le catalogue de
// l'application (« nashi-calculator » → :/i18n/nashi-calculator_en.qm).
//
// Le texte source est en français. Pour une autre langue sans catalogue
// (allemand, ou la locale C d'un système non configuré), l'anglais sert
// de repli : il se lit plus largement que le français.
//
// À appeler juste après la création de l'application, avant de charger
// le QML.
void loadTranslations(QCoreApplication &app, const QString &catalog);

}
