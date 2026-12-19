#pragma once

class QCoreApplication;
class QString;

namespace Nashi {

// Charge les traductions dans la langue de Nashi (kit/language.h : celle
// choisie dans Réglages, sinon celle du système) : celles de Qt (dialogues
// standard), celles de NashiKit, puis le catalogue de l'application
// (« nashi-calculator » → :/i18n/nashi-calculator_en.qm).
//
// Le texte source est en français. Pour une autre langue sans catalogue
// (allemand, ou la locale C d'un système non configuré), l'anglais sert
// de repli : il se lit plus largement que le français.
//
// Puis suit les changements : quand Nashi Core annonce une autre langue,
// les traductions sont rechargées et le QML retraduit, sans relancer.
//
// À appeler juste après la création de l'application, avant de charger
// le QML.
void loadTranslations(QCoreApplication &app, const QString &catalog);

// Retire les traductions chargées par loadTranslations() et recharge
// celles de la langue par défaut (QLocale::setDefault) : pour changer de
// langue sans relancer (nashi-install). Le QML se met à jour par
// retranslate().
void reloadTranslations(QCoreApplication &app, const QString &catalog);

// Ne plus suivre la langue annoncée par Nashi Core : pour un programme qui
// choisit la sienne (nashi-install)
void ignoreLanguageChanges(QCoreApplication &app);

// Retraduit le QML de toutes les fenêtres ouvertes
void retranslate();

// Change la langue de Nashi (Réglages) : par Nashi Core, qui l'annonce à
// toutes les applications ; hors d'une session Nashi, l'écrit et
// l'applique à cette seule application. Faux si la langue n'a pas de
// catalogue ou si le réglage n'a pu être écrit.
bool setLanguage(const QString &code);

}
