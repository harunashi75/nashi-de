#!/usr/bin/env bash
# Construit Nashi OS live :
#   1. les paquets nashi-de-git, nashi-install-git, nashi-greeter-git et
#      nashi-keyring (PKGBUILD de packaging/arch), depuis le dernier commit du
#      dépôt : ce qui n'est pas commité n'y est pas ;
#   2. le dépôt pacman [nashi] dans packaging/out/repo/x86_64 ;
#   3. l'ISO avec mkarchiso (demande sudo) dans packaging/out/iso.
#
# Usage : packaging/build-iso.sh [--repo-only]
#
# Avec GPGKEY (empreinte d'une clé du trousseau GnuPG), les paquets et la
# base sont signés : c'est ce que fait la CI pour le dépôt publié. Sans, ils
# ne le sont pas, ce qui suffit pour l'ISO (son dépôt local est approuvé).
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
cp "$here/arch/PKGBUILD" "$here/arch/nashi-keyring.install" "$out/build/"
sign=()
repo_sign=()
if [ -n "${GPGKEY:-}" ]; then
    sign=(--sign)
    repo_sign=(--sign --key "$GPGKEY")
fi
# Sans -f : si cette version (même commit) est déjà construite, makepkg
# s'arrête avec le code 13 et l'on garde le paquet existant. Le recompiler
# donnerait un fichier du même nom mais d'un autre contenu, que pacman
# refuserait ensuite (somme de contrôle différente de celle déjà en cache).
export NASHI_SRC PKGDEST="$repo"
NASHI_SRC=$(dirname "$here")
# La CI donne NASHI_PKGREL, pour qu'une recompilation du même commit reste une
# mise à jour. makepkg remet pkgrel à 1 quand pkgver() change la version : un
# premier passage fixe donc la version, puis le numéro est posé.
if [ -n "${NASHI_PKGREL:-}" ]; then
    (cd "$out/build" && makepkg --nobuild --nodeps --noconfirm)
    sed -i "s/^pkgrel=.*/pkgrel=$NASHI_PKGREL/" "$out/build/PKGBUILD"
fi
rc=0
(cd "$out/build" && makepkg -s --noconfirm "${sign[@]}") || rc=$?
if [ "$rc" = 13 ]; then
    echo "    déjà construit pour ce commit, paquet conservé"
elif [ "$rc" != 0 ]; then
    exit "$rc"
fi

echo "==> Dépôt [nashi]"
# -R retire du dossier les anciennes versions remplacées. Pas de -n : il
# ignorerait un paquet reconstruit et laisserait une somme de contrôle périmée.
repo-add -R "${repo_sign[@]}" "$repo/nashi.db.tar.gz" "$repo"/nashi-de-git-*.pkg.tar.zst \
    "$repo"/nashi-install-git-*.pkg.tar.zst "$repo"/nashi-greeter-git-*.pkg.tar.zst \
    "$repo"/nashi-keyring-*.pkg.tar.zst

[ "${1:-}" = "--repo-only" ] && exit 0

echo "==> ISO"
sed "s|@NASHI_REPO@|$repo|" "$here/iso/pacman.conf" > "$out/pacman.conf"
# Si findmnt échoue, on s'arrête : un rm -rf suit
still_mounted() {
    local targets
    targets=$(findmnt -rn -o TARGET) || exit 1
    grep -q "^$work/" <<< "$targets"
}

# Un essai interrompu peut laisser /proc ou /dev montés dans le dossier de
# travail : mksquashfs les lirait (des Go de faux fichiers) et rm -rf irait
# jusque dans le système. On démonte d'abord, et on refuse de continuer si
# quelque chose reste monté.
if still_mounted; then
    echo "    montages restants dans $work, démontage"
    findmnt -rn -o TARGET | grep "^$work/" | sort -r | xargs -r sudo umount -l
    if still_mounted; then
        echo "Des montages restent dans $work : à démonter à la main." >&2
        exit 1
    fi
fi
sudo rm -rf "$work"
sudo mkarchiso -v -C "$out/pacman.conf" -w "$work" -o "$out/iso" "$here/iso"
if still_mounted; then
    echo "Montages restants dans $work : pas de nettoyage automatique." >&2
    exit 1
fi
sudo rm -rf "$work"
ls -lh "$out/iso"
