#pragma once

#include <QLocale>
#include <QObject>
#include <QStringList>

namespace Nashi {

// La langue de Nashi, choisie dans Réglages › Région : un code (« fr »,
// « en »), vide pour suivre la langue du système.
//
// Elle est distincte de LANG : elle ne change que les applications Nashi,
// s'applique sans relancer la session, et laisse le reste du système
// (applications d'ailleurs, terminal, messages de pacman) dans sa langue.
//
// Le réglage est dans ~/.config/Nashi/NashiDesktop.conf (clé « language »).
// Nashi Core le change (org.nashi.Core.SetLanguage) et l'annonce
// (LanguageChanged) : loadTranslations() suit ce signal.
QString interfaceLanguage();

// Écrit le réglage. Faux pour une langue sans catalogue
bool writeInterfaceLanguage(const QString &code);

// Les langues de l'interface : celles qui ont un catalogue (le français,
// langue source, en premier). Un catalogue ajouté (docs/TRANSLATING.md)
// apparaît ici sans autre code.
QStringList interfaceLanguages();

// La locale d'une langue de l'interface : la langue choisie, le pays du
// système (« en » sur un système fr_FR donne en_FR : textes en anglais,
// semaine qui commence le lundi). Vide : la locale du système.
QLocale interfaceLocale(const QString &code);

// Prévient d'un changement de langue, une fois les traductions rechargées
// et le QML retraduit : pour ce qui ne passe pas par tr() (lexique
// d'Airi, phrases de sa voix).
class LanguageNotifier : public QObject
{
    Q_OBJECT

public:
    static LanguageNotifier *instance();

signals:
    void changed();

private:
    using QObject::QObject;
};

}
