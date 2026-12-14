#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

// Ce que la ligne (ui/AskBar.qml) comprend d'elle-même, sans le bureau :
// ses listes, la recherche des actions par mots-clés, et les mots qui
// disent ce qu'Entrée va faire. Sans état : testé seul (tst_linewords).
class LineWords : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    // Minuscules sans accents : « Éteindre » → « eteindre »
    Q_INVOKABLE static QString simplify(const QString &text);

    // La liste que le texte demande : « apps », « tray » (arrière-plan),
    // « clipboard » (presse-papiers), ou vide
    Q_INVOKABLE static QString listFor(const QString &text);

    // Les actions { title, keywords, available… } dont chaque mot tapé
    // commence un mot du titre ou des mots-clés ; cinq au plus
    Q_INVOKABLE static QVariantList matchActions(const QString &text, const QVariantList &actions);

    // Ce qu'Entrée va faire pour une demande comprise (« Volume à 30 % ») ;
    // vide quand la phrase tapée est plus claire (conversation, commande)
    Q_INVOKABLE static QString describe(const QString &kind, const QString &value = {});
};
