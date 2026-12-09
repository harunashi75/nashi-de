#!/bin/sh
# Installe Nashi DE sur une Arch fraîche, sans plasma-desktop, pour l'essai
# de la phase 3 (voir DEPENDANCES.md), sur le portable de test.
#
#   tools/test/install-arch.sh          sans plasma-desktop (toutes les fonctions)
#   tools/test/install-arch.sh minimal  sans plasma-workspace non plus
#                                       (portail GTK, pas de PowerDevil)
#
# À lancer depuis le dossier des sources, avec un compte qui peut utiliser sudo.
# Après le redémarrage : choisir « Nashi DE » à l'écran de connexion, puis
# lancer tools/test/check-session.sh dans Nashi Terminal.

set -eu

MODE=complet
for arg in "$@"; do
    case "$arg" in
        complet|minimal) MODE="$arg" ;;
        *) echo "usage : $0 [complet|minimal]" >&2; exit 2 ;;
    esac
done

SRC="$(cd "$(dirname "$0")/../.." && pwd)"
[ -f "$SRC/CMakeLists.txt" ] || { echo "sources introuvables dans $SRC" >&2; exit 1; }

# Liste de DEPENDANCES.md, section « Paquets d'une installation complète »
COMMON="cmake pkgconf python git base-devel qt6-base qt6-declarative \
qt6-shadertools qt6-svg qt6-webengine qt6-multimedia qt6-multimedia-ffmpeg \
kconfig kcoreaddons kservice kio kio-extras kglobalaccel kguiaddons \
solid kcolorscheme libkscreen layer-shell-qt \
kwin kscreenlocker polkit-kde-agent xorg-xwayland pipewire pipewire-pulse \
wireplumber libpulse networkmanager bluez udisks2 accountsservice cups \
libarchive libvterm pacman-contrib kwallet-pam ttf-ubuntu-font-family \
xdg-desktop-portal greetd"

SERVICES="NetworkManager cups bluetooth"

if [ "$MODE" = complet ]; then
    EXTRA="powerdevil xdg-desktop-portal-kde"
else
    EXTRA="xdg-desktop-portal-gtk"
fi

echo "== Paquets ($MODE)"
# shellcheck disable=SC2086
sudo pacman -Syu --needed --noconfirm $COMMON mesa $EXTRA

echo "== Compilation"
cmake -S "$SRC" -B "$SRC/build-test" -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build "$SRC/build-test" -j"$(nproc)"

echo "== Tests (hors écran, résultat indicatif)"
QT_QPA_PLATFORM=offscreen ctest --test-dir "$SRC/build-test" --output-on-failure \
    || echo "!! des tests échouent : voir ci-dessus"

echo "== Installation"
sudo cmake --install "$SRC/build-test"

echo "== Services"
# shellcheck disable=SC2086
sudo systemctl enable $SERVICES
# Nashi Login Manager, à la place d'un gestionnaire déjà activé
sudo systemd-tmpfiles --create
sudo systemctl enable --force nashi-login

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
echo "  $SRC/tools/test/check-session.sh"
echo "dans Nashi Terminal."
