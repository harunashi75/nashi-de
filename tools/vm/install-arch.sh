#!/bin/sh
# Installe Nashi DE sur une Arch fraîche, sans plasma-desktop, pour l'essai
# de la phase 3 (voir DEPENDANCES.md). Pensé pour une machine virtuelle.
#
#   tools/vm/install-arch.sh            sans plasma-desktop (toutes les fonctions)
#   tools/vm/install-arch.sh minimal    sans plasma-workspace non plus (SDDM,
#                                       portail GTK, pas de PowerDevil)
#
# Ajouter --metal sur une vraie machine (pas de VirtualBox).
# À lancer depuis le dossier des sources, avec un compte qui peut utiliser sudo.
# Après le redémarrage : choisir « Nashi DE » à l'écran de connexion, puis
# lancer tools/vm/check-session.sh dans Nashi Terminal.

set -eu

# --metal : vraie machine, sans les outils VirtualBox
METAL=0
MODE=complet
for arg in "$@"; do
    case "$arg" in
        --metal) METAL=1 ;;
        complet|minimal) MODE="$arg" ;;
        *) echo "usage : $0 [complet|minimal] [--metal]" >&2; exit 2 ;;
    esac
done

SRC="$(cd "$(dirname "$0")/../.." && pwd)"
[ -f "$SRC/CMakeLists.txt" ] || { echo "sources introuvables dans $SRC" >&2; exit 1; }

# Liste de DEPENDANCES.md, section « Paquets d'une installation complète »
COMMON="cmake pkgconf python git base-devel qt6-base qt6-declarative \
qt6-svg qt6-webengine qt6-multimedia qt6-multimedia-ffmpeg \
kconfig kcoreaddons kservice kio kio-extras kglobalaccel kguiaddons \
kauth solid kcolorscheme libkscreen layer-shell-qt \
kwin kscreenlocker polkit-kde-agent xorg-xwayland pipewire pipewire-pulse \
wireplumber libpulse networkmanager bluez udisks2 accountsservice cups \
libarchive libvterm pacman-contrib kwallet-pam ttf-ubuntu-font-family \
xdg-desktop-portal"

# Machine virtuelle VirtualBox : presse-papiers, taille d'écran, horloge
GUEST="mesa"
SERVICES="NetworkManager cups bluetooth"
if [ "$METAL" = 0 ]; then
    GUEST="virtualbox-guest-utils mesa"
    SERVICES="$SERVICES vboxservice"
fi

if [ "$MODE" = complet ]; then
    EXTRA="powerdevil xdg-desktop-portal-kde plasma-login-manager"
    DM=plasmalogin
else
    EXTRA="xdg-desktop-portal-gtk sddm"
    DM=sddm
fi

echo "== Paquets ($MODE)"
# shellcheck disable=SC2086
sudo pacman -Syu --needed --noconfirm $COMMON $GUEST $EXTRA

echo "== Compilation"
cmake -S "$SRC" -B "$SRC/build-vm" -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build "$SRC/build-vm" -j"$(nproc)"

echo "== Tests (hors écran, résultat indicatif)"
QT_QPA_PLATFORM=offscreen ctest --test-dir "$SRC/build-vm" --output-on-failure \
    || echo "!! des tests échouent : voir ci-dessus"

echo "== Installation"
sudo cmake --install "$SRC/build-vm"

if [ "$MODE" = complet ]; then
    # plasma-workspace fournit l'entrée « Plasma (Wayland) » alors que
    # plasma-desktop manque : choisie par erreur, elle reste sur son écran
    # de chargement. Nashi est donc la session proposée d'office.
    echo "== Session proposée par Plasma Login Manager : Nashi"
    sudo install -d /etc/plasmalogin.conf.d
    printf '[Greeter]\nPreselectedSession=nashi.desktop\n' \
        | sudo tee /etc/plasmalogin.conf.d/nashi.conf >/dev/null
fi

echo "== Services"
# shellcheck disable=SC2086
sudo systemctl enable $SERVICES "$DM"

echo "== Plasma absent ?"
ok=1
if pacman -Q plasma-desktop >/dev/null 2>&1; then
    echo "!! plasma-desktop est installé"; ok=0
fi
if [ "$MODE" = minimal ] && pacman -Q plasma-workspace >/dev/null 2>&1; then
    echo "!! plasma-workspace est installé, tiré par :"
    pacman -Qi plasma-workspace | sed -n 's/^Required By *: /   /p'
    ok=0
fi
[ "$ok" = 1 ] && echo "ok"

echo
echo "Terminé. Redémarrer, choisir « Nashi DE » à la connexion, puis lancer"
echo "  $SRC/tools/vm/check-session.sh"
echo "dans Nashi Terminal."
