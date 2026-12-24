#!/bin/sh
# Vérifie une session Nashi lancée sans Plasma (essai de la phase 3).
# À lancer dans Nashi Terminal, une fois connecté. N'écrit rien.

LOG="${XDG_STATE_HOME:-$HOME/.local/state}/nashi/session.log"
fail=0

check() {   # check <description> <commande…>
    label="$1"; shift
    if "$@" >/dev/null 2>&1; then
        echo "ok    $label"
    else
        echo "ÉCHEC $label"; fail=1
    fi
}

info() {    # comme check, sans compter l'échec (fonction facultative)
    label="$1"; shift
    if "$@" >/dev/null 2>&1; then echo "ok    $label"; else echo "--    $label"; fi
}

bus() { busctl --user status "$1"; }

echo "== Paquets"
check "plasma-desktop absent"             sh -c '! pacman -Q plasma-desktop'
info  "plasma-workspace absent"           sh -c '! pacman -Q plasma-workspace'

echo "== Session"
check "XDG_CURRENT_DESKTOP=Nashi:KDE"     test "${XDG_CURRENT_DESKTOP:-}" = "Nashi:KDE"
check "kwin_wayland"                      pgrep -x kwin_wayland
check "superviseur"                       pgrep -f nashi-session-supervisor
check "shell nashi-desktop"               pgrep -x nashi-desktop
check "plasmashell absent"                sh -c '! pgrep -x plasmashell'
check "agent polkit"                      pgrep -f polkit-kde-authentication-agent-1

echo "== Services D-Bus"
check "notifications (shell)"             bus org.freedesktop.Notifications
check "raccourcis globaux"                bus org.kde.kglobalaccel
check "verrouillage"                      bus org.freedesktop.ScreenSaver
check "pont KWin"                         bus org.nashi.Desktop
info  "PowerDevil (énergie)"              bus org.kde.Solid.PowerManagement
info  "portails"                          bus org.freedesktop.portal.Desktop
check "logind"                            busctl status org.freedesktop.login1
info  "NetworkManager"                    busctl status org.freedesktop.NetworkManager
info  "UDisks2"                           busctl status org.freedesktop.UDisks2
info  "AccountsService"                   busctl status org.freedesktop.Accounts
info  "audio (pactl)"                     pactl info

echo "== Journal de session ($LOG)"
if [ -f "$LOG" ]; then
    # Modules, plugins ou programmes manquants : signe d'une dépendance
    # oubliée. « Could not register app ID » vient du portail, sans effet.
    if grep -nE 'module "[^"]+" is not installed|not found|No such file|Could not (load|find)|cannot open shared object|FailedToStart|failed to start' "$LOG" \
        | grep -v 'Could not register app ID'; then
        echo "ÉCHEC lignes suspectes ci-dessus"; fail=1
    else
        echo "ok    aucun module ni programme manquant"
    fi
else
    echo "ÉCHEC journal absent"; fail=1
fi

echo
[ "$fail" = 0 ] && echo "Tout est bon." || echo "Au moins un échec : noter le résultat dans AMELIORATIONS.md."
exit "$fail"
