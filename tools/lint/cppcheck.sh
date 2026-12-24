#!/bin/sh
# Analyse statique du C++ (cppcheck) : erreurs et avertissements seulement, les
# remarques de style et de vitesse noieraient le reste. CPPCHECK désigne un
# autre cppcheck.
#
#   tools/lint/cppcheck.sh

set -eu
cd "$(dirname "$0")/../.."

# Écartés, après lecture :
# - uninitMemberVarNoCtor : des structures toujours construites champ par champ ;
# - unknownMacro : les macros de Qt et de KWin ;
# - danglingTempReference : une référence sur le membre d'un objet temporaire,
#   que le C++ garde en vie ;
# - CastIntegerToAddressAtReturn : un QPointer rendu comme pointeur.
"${CPPCHECK:-cppcheck}" --enable=warning,portability --std=c++20 --language=c++ --library=qt \
    --inline-suppr --error-exitcode=1 -j"$(nproc)" --quiet \
    --suppress=missingIncludeSystem --suppress=uninitMemberVarNoCtor --suppress=unknownMacro \
    --suppress=danglingTempReference:src/spatial/spatialcontroller.cpp \
    --suppress=CastIntegerToAddressAtReturn:apps/editor/editorbackend.h \
    -I src -I kit src kit apps libs style kwin
