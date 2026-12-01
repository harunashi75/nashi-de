# Session Nashi DE

## Installer

Depuis le dossier du projet (n'importe où sur le disque) :

    cmake -S . -B build
    cmake --build build -j
    sudo cmake --install build

Puis, à l'écran de connexion (Plasma Login Manager), choisir **Nashi DE**.

Pour les fonctions d'énergie et de verrouillage, installer aussi
PowerDevil et KScreenLocker de Plasma 6, avec leurs modules de réglages
accessibles via `kcmshell6`.

Ce qui est installé (préfixe `/usr/local` par défaut) :

| Fichier | Emplacement |
|---|---|
| shell | `bin/nashi-desktop` |
| lanceur de session | `bin/startnashi` |
| préparation de session | `libexec/nashi-session-run` |
| script KWin | `share/nashi/kwin/nashi-bridge/` |
| schémas de couleurs KDE | `share/color-schemes/Nashi*.colors` |
| licence | `share/licenses/nashi-desktop/LICENSE` |
| entrée de session | `/usr/share/wayland-sessions/nashi.desktop` |

Tout se règle à la configuration :

- `-DCMAKE_INSTALL_PREFIX=/usr` : autre préfixe (paquet de distribution) ;
- `-DNASHI_WAYLAND_SESSIONS_DIR=…` : autre dossier de sessions (par
  défaut `/usr/share`, que tous les gestionnaires de connexion lisent) ;
- `DESTDIR=… cmake --install build` : installation dans un dossier
  d'empaquetage.

Et au lancement, par variables d'environnement : `NASHI_SESSION_RUN`
(lu par `startnashi`), `NASHI_BIN` et `NASHI_POLKIT_AGENT` (lus par
`nashi-session-run`), `NASHI_POWERDEVIL` (chemin vers `org_kde_powerdevil`)
et `NASHI_KWIN_SCRIPT` (lu par le shell).

Les schémas de couleurs installés sont appliqués aux applications KDE
quand on change de thème dans Nashi. Les réglages d'énergie et de
verrouillage sont enregistrés par les modules KDE et partagés avec
Plasma pour le même compte.

### Développer sans réinstaller à chaque build

La session lance le shell installé. Pour qu'elle lance directement
celui du dossier de build, remplacer le shell installé par un lien :

    sudo ln -sf "$PWD/build/nashi-desktop" /usr/local/bin/nashi-desktop

Lancé depuis son dossier de build, le shell utilise le script KWin des
sources. Un `cmake --install` ultérieur remplace le lien par une copie.

### Depuis une installation antérieure

Les anciens `startnashi` et `nashi.desktop` installés à la main sont
remplacés aux mêmes emplacements par `cmake --install`. La variable
`NASHI_DIR` n'existe plus. Les copies manuelles des schémas dans
`~/.local/share/color-schemes` peuvent être retirées.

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
- expose au script le service `org.nashi.Desktop` (`/KWinBridge`),
  réservé au processus KWin : tout autre appelant reçoit
  « Access denied ». Les commandes de fenêtre (réduire, restaurer,
  fermer) passent en JSON, sans raccourci global intermédiaire ;
- fournit le serveur de notifications (`org.freedesktop.Notifications`) ;
- lance PowerDevil après le serveur de notifications si le service est
  installé et qu'aucune instance ne tourne déjà sur le bus de session.
  Le shell arrête le processus qu'il a lancé en quittant ;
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

## Énergie et verrouillage

Dans **Réglages Nashi → Énergie**, le bouton **Configurer** sous **Mise en
veille de l’écran** ouvre les profils KDE. Le délai d'extinction de
l'écran se règle par profil, notamment sur secteur et sur batterie.
PowerDevil applique aussi les autres réglages des profils, dont la veille
de la machine.

Le verrouillage de KWin s'utilise depuis le panneau rapide ou la page
Énergie. Le module **Verrouillage automatique** permet de régler le
délai d'inactivité et le verrouillage avant la veille, activé par défaut
par KScreenLocker. Nashi demande aussi à logind de verrouiller sa session
à la fermeture du capot, même si le profil PowerDevil laisse la machine
allumée.

## Pas encore couvert

- **Autostart XDG** : volontairement non lancé (il démarrerait
  plasmashell). Les applications qui doivent démarrer avec la session
  doivent être ajoutées à `session/nashi-session-run`.
- Aucun fond d'écran, thème de curseur ou décoration de fenêtre propre à
  Nashi : ce sont ceux de KDE (Breeze).
