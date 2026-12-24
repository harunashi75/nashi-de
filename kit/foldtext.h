#pragma once

#include <QString>

namespace Nashi {

// Le même texte sans accents ni majuscules, pour comparer et chercher :
// « Éléphant » → « elephant ». La seule version pour tout Nashi ; l'apostrophe
// et les espaces restent à l'appelant.
//
// IntentEngine::fold garde la sienne : elle rend exactement un caractère pour
// un caractère, pour retrouver la valeur dans la phrase d'origine.
inline QString foldText(const QString &text)
{
    QString result = text.normalized(QString::NormalizationForm_D).toCaseFolded();
    result.removeIf([](QChar c) { return c.category() == QChar::Mark_NonSpacing; });
    return result;
}

}
