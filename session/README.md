# Session Nashi DE

Installer (nécessite les droits administrateur) :

    sudo install -m 755 session/startnashi /usr/local/bin/startnashi
    sudo install -m 644 session/nashi.desktop /usr/share/wayland-sessions/nashi.desktop

Schémas de couleurs (utilisateur) :

    mkdir -p ~/.local/share/color-schemes
    cp data/color-schemes/*.colors ~/.local/share/color-schemes/

Script KWin (liste et contrôle des fenêtres) :

    kpackagetool6 --type KWin/Script --install kwin/nashi-bridge

L'ancienne session « Nova Desktop » (`startnova`, `nova.desktop`) peut être retirée.
