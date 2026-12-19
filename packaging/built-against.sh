#!/bin/sh
# Les versions d'Arch qui obligent à recompiler Nashi, une par ligne.
# Publiées avec le dépôt [nashi] (built-against.txt) : la CI les compare à
# celles des dépôts Arch et recompile dès que l'une change.
#
#   kwin                  version exacte : l'identifiant des plugins KWin la
#                         contient, l'effet nashi-corners compilé pour une
#                         autre version n'est pas chargé (coins carrés)
#   qt6-base              version mineure : les fichiers QML précompilés
#   libtorrent-rasterbar, libvterm
#                         soname qui change avec la version
#
# Usage : packaging/built-against.sh          versions installées
#         packaging/built-against.sh --repo   versions des dépôts (pacman -Sy avant)
set -eu
export LC_ALL=C

for pkg in kwin qt6-base libtorrent-rasterbar libvterm; do
    if [ "${1:-}" = --repo ]; then
        version=$(pacman -Si "$pkg" | sed -n 's/^Version *: //p' | head -n 1)
    else
        version=$(pacman -Q "$pkg" | cut -d' ' -f2)
    fi
    # Sans pkgrel : une reconstruction d'Arch ne change pas l'ABI
    version=${version%-*}
    case $pkg in
        qt6-*) version=$(echo "$version" | cut -d. -f1,2) ;;
    esac
    echo "$pkg $version"
done
