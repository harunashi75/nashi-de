# Session Nashi DE

## Installer (une seule fois, droits administrateur)

    cd ~/Downloads/nashi_os
    cmake -S . -B build && cmake --build build -j
    sudo install -m 755 session/startnashi /usr/local/bin/startnashi
    sudo install -m 644 session/nashi.desktop /usr/share/wayland-sessions/nashi.desktop

Puis, à l'écran de connexion (Plasma Login Manager), choisir **Nashi DE**.
Si le projet n'est pas dans `~/Downloads/nashi_os`, exporter `NASHI_DIR`
dans `/usr/local/bin/startnashi`.

Facultatif — schémas de couleurs appliqués aux applications KDE quand
on change de thème dans Nashi :

    mkdir -p ~/.local/share/color-schemes
    cp data/color-schemes/*.colors ~/.local/share/color-schemes/

Sans eux, le changement de thème ne concerne que Nashi (un
avertissement est écrit dans le journal). C'est la seule configuration
KDE que Nashi modifie : `kwinrc` et les effets de KWin ne sont jamais
touchés.

L'ancienne session « Nova Desktop » (`/usr/local/bin/startnova`,
`/usr/share/wayland-sessions/nova.desktop`) peut être retirée.

## Ce que fait la session

`startnashi` lance `kwin_wayland`, qui démarre `nashi-session-run`, qui :

1. importe l'environnement graphique dans D-Bus et systemd --user ;
2. démarre l'agent d'authentification polkit ;
3. devient le shell (`build/nashi-desktop`) — quitter le shell termine
   la session.

Le shell lui-même :

- charge le script KWin `nashi-bridge` (suivi des fenêtres) et le retire
  en quittant : rien à installer avec `kpackagetool` ;
- fournit le serveur de notifications (`org.freedesktop.Notifications`) ;
- réserve le raccourci global **Ctrl+Space** (voir ci-dessous) ;
- impose le style Qt « Basic » à sa propre interface (le style KDE
  ferait disparaître les icônes), sans changer l'environnement des
  autres applications.

## Raccourci du lanceur

Par défaut `Ctrl+Space`. **Attention** : c'est aussi le raccourci par
défaut de fcitx5 pour basculer la saisie (Mozc). KWin l'intercepte avant
fcitx5. Pour changer, ajouter dans `~/.config/Nashi/Nashi.conf` :

    [shortcuts]
    launcher=Alt+Space

ou le modifier dans Réglages système > Raccourcis > Nashi.

## Pas encore couvert

- **Verrouillage d'écran** : KWin est lancé avec `--no-lockscreen`, donc
  le bouton « Verrouiller » est grisé.
- **Gestion d'énergie** (extinction/mise en veille automatiques de
  l'écran) : `powerdevil` n'est pas démarré.
- **Autostart XDG** : volontairement non lancé (il démarrerait
  plasmashell). Les applications qui doivent démarrer avec la session
  doivent être ajoutées à `session/nashi-session-run`.
- Aucun fond d'écran, thème de curseur ou décoration de fenêtre propre à
  Nashi : ce sont ceux de KDE (Breeze).
