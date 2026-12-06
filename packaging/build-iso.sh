#!/usr/bin/env bash
# Construit Nashi OS live :
#   1. le paquet nashi-de-git (PKGBUILD de packaging/arch), depuis le
#      dernier commit du dépôt : ce qui n'est pas commité n'y est pas ;
#   2. le dépôt pacman [nashi] dans packaging/out/repo/x86_64 ;
#   3. l'ISO avec mkarchiso (demande sudo) dans packaging/out/iso.
#
# Usage : packaging/build-iso.sh [--repo-only]
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
out="$here/out"
repo="$out/repo/x86_64"
work="$out/work"

if [ "$(id -u)" = 0 ]; then
    echo "À lancer en utilisateur normal : makepkg refuse root, sudo est demandé pour mkarchiso." >&2
    exit 1
fi

mkdir -p "$repo"

echo "==> Paquet nashi-de-git"
# Copie : makepkg réécrit pkgver dans le PKGBUILD qu'il construit.
mkdir -p "$out/build"
cp "$here/arch/PKGBUILD" "$out/build/PKGBUILD"
(cd "$out/build" && NASHI_SRC="$(dirname "$here")" PKGDEST="$repo" makepkg -sf --noconfirm)

echo "==> Dépôt [nashi]"
# -R retire du dossier les anciennes versions remplacées.
repo-add -R -n "$repo/nashi.db.tar.gz" "$repo"/nashi-de-git-*.pkg.tar.zst

[ "${1:-}" = "--repo-only" ] && exit 0

echo "==> ISO"
sed "s|@NASHI_REPO@|$repo|" "$here/iso/pacman.conf" > "$out/pacman.conf"
sudo rm -rf "$work"
sudo mkarchiso -v -C "$out/pacman.conf" -w "$work" -o "$out/iso" "$here/iso"
sudo rm -rf "$work"
ls -lh "$out/iso"
