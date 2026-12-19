#!/usr/bin/env bash
# Catalogues de traduction (.ts) : à jour avec le code, et ce qui reste à
# traduire. Lancé par la CI après la compilation ; à lancer aussi avant
# d'envoyer un changement de texte.
#
#   tools/i18n/check-catalogs.sh [dossier de compilation]   (build par défaut)
#
# 1. Régénère les catalogues (cible update_translations de CMake).
# 2. Échoue si un catalogue suivi par git a changé : un texte du code a été
#    ajouté, modifié ou retiré sans que les catalogues suivent. Il suffit
#    alors de lancer la même cible et d'envoyer les .ts avec le changement.
# 3. Affiche, par catalogue, les chaînes pas encore traduites (sans échouer :
#    le texte source s'affiche à leur place). Dans GitHub Actions, le tableau
#    va aussi dans le résumé de la tâche.

set -euo pipefail

build=${1:-build}
root=$(git rev-parse --show-toplevel)
cd "$root"

# lupdate parle beaucoup (il lit aussi les icônes SVG) : sa sortie n'est
# montrée que s'il échoue
if ! output=$(cmake --build "$build" --target update_translations 2>&1); then
    echo "$output"
    exit 1
fi

status=0
changed=$(git status --porcelain -- '*.ts')
if [[ -n $changed ]]; then
    echo "Catalogues pas à jour avec le code :"
    echo "$changed"
    git --no-pager diff --stat -- '*.ts'
    echo
    echo "Lancer : cmake --build $build --target update_translations"
    echo "puis envoyer les fichiers .ts avec le changement."
    status=1
fi

# Ce qui reste à traduire, langue par langue (le français est la source :
# ses catalogues ne servent qu'aux pluriels)
report="| Catalogue | À traduire | Total |"$'\n'"|---|---:|---:|"
missing_total=0
while IFS= read -r file; do
    [[ $file == *_fr.ts ]] && continue
    total=$(grep -c '<message' "$file" || true)
    missing=$(grep -c 'type="unfinished"' "$file" || true)
    missing_total=$((missing_total + missing))
    (( missing > 0 )) && report+=$'\n'"| \`$file\` | $missing | $total |"
done < <(git ls-files -- '*.ts' | sort)

echo
if (( missing_total == 0 )); then
    echo "Tout est traduit."
else
    echo "Chaînes à traduire : $missing_total"
    echo "$report"
fi
if [[ -n ${GITHUB_STEP_SUMMARY:-} ]]; then
    {
        echo "### Traductions"
        if (( missing_total == 0 )); then echo "Tout est traduit."; else echo "$report"; fi
    } >> "$GITHUB_STEP_SUMMARY"
fi

exit "$status"
