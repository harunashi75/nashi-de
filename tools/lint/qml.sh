#!/bin/sh
# Analyse du QML (qmllint) sur un dossier déjà compilé. qmllint ne connaît pas
# tous les types de Nashi : les catégories ci-dessous ne sont donc que du bruit
# pour l'instant. Toute autre catégorie fait échouer : ce filet attrape les
# fautes d'un genre nouveau, pas tout.
#
#   tools/lint/qml.sh [dossier de compilation]

set -eu
cd "$(dirname "$0")/../.."
build=${1:-build}
ignored='unqualified|import|unresolved-type|missing-property|required|id-shadows-member|unused-imports|confusing-expression-statement|comma|unresolved-alias'

log=$(mktemp)
trap 'rm -f "$log"' EXIT
cmake --build "$build" --target all_qmllint >"$log" 2>&1 || { cat "$log"; exit 1; }
found=$(grep -E '^(Warning|Error|Info): .*\[[A-Za-z0-9.-]+\]$' "$log" \
    | grep -vE "\[($ignored)\]\$" || true)
if [ -n "$found" ]; then
    printf '%s\n' "$found"
    echo "qmllint : des remarques d'un genre nouveau, ci-dessus." >&2
    exit 1
fi
echo "qmllint : rien de nouveau."
