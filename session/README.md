# Session Nashi DE

## Installer

Nashi Terminal requiert **libvterm 0.3** ou ultérieur et ses fichiers de
développement, ainsi que `pkg-config` pour la compilation. Sur Arch,
installer les paquets `libvterm` et `pkgconf`.

Depuis le dossier du projet (n'importe où sur le disque) :

    cmake -S . -B build
    cmake --build build -j
    sudo cmake --install build

Puis, à l'écran de connexion, choisir **Nashi DE** dans le sélecteur de sessions.

Nashi Settings utilise **libkscreen** de Plasma 6 pour la configuration
des écrans. Pour l’énergie et le verrouillage, installer aussi PowerDevil
et KScreenLocker de Plasma 6. Le module de verrouillage automatique est
accessible via `kcmshell6`.

Ce qui est installé (préfixe `/usr/local` par défaut) :

| Fichier | Emplacement |
|---|---|
| shell | `bin/nashi-desktop` |
| applications | `bin/nashi-files`, `bin/nashi-terminal`, `bin/nashi-settings` |
| lanceur de session | `bin/startnashi` |
| préparation de session | `libexec/nashi-session-run` |
| script KWin | `share/nashi/kwin/nashi-bridge/` |
| schémas de couleurs KDE | `share/color-schemes/Nashi*.colors` |
| licence | `share/licenses/nashi-desktop/LICENSE` |
| entrée de session | `/usr/share/wayland-sessions/nashi.desktop` |
| thème de connexion Nashi pour SDDM Qt 6 | `/usr/share/sddm/themes/nashi/` |
| fond de connexion pour Plasma Login Manager | `share/nashi/login/nashi-login.jpg` |
| curseurs Nashi | `share/icons/Nashi/` |
| décorations de fenêtre Nashi | `share/aurorae/themes/Nashi/` |

Tout se règle à la configuration :

- `-DCMAKE_INSTALL_PREFIX=/usr` : autre préfixe (paquet de distribution) ;
- `-DNASHI_WAYLAND_SESSIONS_DIR=…` : autre dossier de sessions (par
  défaut `/usr/share/wayland-sessions`) ;
- Le dossier des thèmes SDDM se règle avec `-DNASHI_SDDM_THEMES_DIR=…`.
- `DESTDIR=… cmake --install build` : installation dans un dossier
  d'empaquetage.

Et au lancement, par variables d'environnement : `NASHI_SESSION_RUN`
(lu par `startnashi`), `NASHI_BIN` et `NASHI_POLKIT_AGENT` (lus par
`nashi-session-run`), `NASHI_POWERDEVIL` (chemin vers `org_kde_powerdevil`)
et `NASHI_KWIN_SCRIPT` (lu par le shell).

Les schémas de couleurs installés sont appliqués aux applications KDE
quand on change de thème dans Nashi. Les réglages d’énergie, d’affichage sous KWin et de verrouillage sont
partagés avec Plasma pour le même compte.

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
- affiche les icônes StatusNotifierItem dans la barre du haut ;
- lance PowerDevil après le serveur de notifications si le service est
  installé et qu'aucune instance ne tourne déjà sur le bus de session.
  Le shell arrête le processus qu'il a lancé en quittant ;
- lance les applications déclarées dans les dossiers XDG d'autostart
  après l'initialisation du shell ;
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

## Fichiers, terminal et presse-papiers

**Nashi Files** et **Nashi Terminal** sont accessibles dans le lanceur et
depuis le menu du bureau. Nashi Files affiche jusqu’à quatre dossiers à
la fois. La recherche et la barre de chemin agissent sur la vue
sélectionnée. Dans le menu du dossier, **Ouvrir dans Nashi Terminal**
démarre un shell dans ce dossier.

Nashi Terminal démarre le shell interactif indiqué par `$SHELL`. Les
réglages du terminal permettent de choisir le shell des nouveaux onglets,
la taille du texte, la longueur du défilement, la barre de commande et
les notifications de sonnerie. Chaque shell utilise son historique natif.
Avec Bash, les commandes sont ajoutées à l’historique dès le retour de
l’invite, même si plusieurs onglets sont ouverts. Tab complète la saisie,
Ctrl+R recherche une commande et Ctrl+D termine la session quand la ligne
est vide.

- Ctrl+Maj+T ouvre un onglet et Ctrl+Maj+W le ferme. Ctrl+Page précédente
  ou suivante change d’onglet. Alt+1 à Alt+9 sélectionne un onglet par son
  numéro. La fermeture demande confirmation si des processus sont actifs.
- Ctrl+Plus, Ctrl+Moins et Ctrl+0 modifient ou réinitialisent le zoom.
- Ctrl+Maj+C copie la sélection et Ctrl+Maj+V colle. Maj+Page précédente
  ou suivante parcourt le défilement.
- Ctrl+Maj+F recherche dans la sortie et le défilement de l’onglet courant.
  F3 et Maj+F3 parcourent les résultats. Ctrl+clic ouvre les liens HTTP(S)
  imprimés dans la sortie.
- Une sonnerie dans un onglet ou une fenêtre en arrière-plan marque
  l’onglet et déclenche une notification du bureau.


L’icône **Presse-papiers** de la barre du haut ouvre jusqu’à 25 textes
récents de la session Nashi. Le raccourci est **Meta+V** s’il est libre. Sélectionner une
entrée la replace dans le presse-papiers. Le panneau permet aussi de
retirer une entrée, de vider tout l’historique ou de suspendre la capture.

## Énergie et verrouillage

Dans **Nashi Settings → Énergie**, les délais d’atténuation et d’extinction
de l’écran, l’action après inactivité et l’action du capot se règlent par
profil PowerDevil, sur secteur, sur batterie ou quand la batterie est
faible. Les modes de puissance sont proposés lorsque le service les expose.

Le verrouillage de KWin s’utilise depuis le menu **Session** de la barre
du haut ou la page **Énergie**. Le module **Verrouillage automatique** permet de régler le
délai d'inactivité et le verrouillage avant la veille, activé par défaut
par KScreenLocker. Nashi demande aussi à logind de verrouiller sa session
à la fermeture du capot, même si le profil PowerDevil laisse la machine
allumée.

## Affichage

Dans **Nashi Settings → Affichage**, sélectionnez un écran pour régler sa
résolution, sa fréquence et son échelle. Glissez les écrans dans le schéma
pour les disposer. Après **Appliquer**, le compositeur revient à la
configuration précédente si le test n’est pas confirmé dans les 15 secondes.

## Langue, réseau et maintenance

**Langue, région et heure** utilise les services systemd `locale1` et
`timedate1` et propose les locales installées. Les applications qui
suivent les réglages système chargent la langue et les formats à leur
prochain lancement dans une nouvelle session.

**Réseau** utilise `nmcli` pour les informations de connexion, les DNS des
profils actifs et les VPN NetworkManager. L’import OpenVPN requiert le
module NetworkManager correspondant. Les imprimantes utilisent les
outils CUPS et leur gestionnaire pour l’ajout de matériel.

**Mises à jour** utilise PackageKit ou, quand il est installé,
`checkupdates` sur Arch. Sur Arch, Réglages ouvre la mise à jour complète
dans Konsole avec l’outil de la distribution ou Pacman.

## Applications au démarrage

Dans **Nashi Settings → Démarrage → Applications au démarrage**, le
bouton **Gérer** ouvre le module KDE qui ajoute, désactive ou retire les
applications et les scripts à lancer à la prochaine connexion.

Nashi lit les fichiers `.desktop` dans `${XDG_CONFIG_HOME:-~/.config}/autostart`
et dans les dossiers `autostart` des répertoires de `XDG_CONFIG_DIRS`
(`/etc/xdg` par défaut). Une entrée personnelle de même nom a priorité,
y compris avec `Hidden=true`. Les règles `OnlyShowIn` et `NotShowIn`
s'appliquent à l'identité **Nashi**. Les entrées réservées à Plasma
restent dans Plasma, et les services déjà pris en charge par la session
gardent leur démarrage propre. `NASHI_SKIP_AUTOSTART=1` désactive le
lancement des applications pour un essai de session.

## Écran de connexion

### Avec Plasma Login Manager

Dans **Nashi Settings → Démarrage → Écran de connexion**, copier le chemin
du fond Nashi et ouvrir **Configurer**. Dans le module, sélectionner le
type de fond **Image**, ajouter l'image depuis ce chemin, puis appliquer.
L'interface de connexion de Plasma utilise alors le fond Nashi.

### Avec SDDM Qt 6

Le thème Nashi fournit son propre formulaire de connexion. SDDM gère
l'authentification et le lancement de la session. Si SDDM Qt 6 est le
gestionnaire de connexion du système, sélectionner le thème `nashi`
en ajoutant ce réglage dans `/etc/sddm.conf.d/50-nashi.conf`.

    [Theme]
    Current=nashi

Le thème prend effet au prochain démarrage de SDDM. Le greeter Qt 6 de
la distribution permet de tester le rendu dans une fenêtre.

    sddm-greeter-qt6 --test-mode --theme /usr/share/sddm/themes/nashi

Le binaire peut s'appeler `sddm-greeter` sur certaines distributions.

## Curseurs et décorations de fenêtre

À la connexion, Nashi charge son thème de curseurs et ses barres de titre
Aurorae. Le thème s'applique aux fenêtres décorées par KWin. Les
applications qui dessinent leur propre barre de titre gardent leur style.
Les réglages de thème sont chargés uniquement dans la session Nashi.
`NASHI_USE_SYSTEM_THEME=1` permet de démarrer la session avec ses thèmes
système. Les curseurs rares utilisent Breeze en secours.

## Icônes d'applications

La zone de notification de la barre du haut affiche les icônes
StatusNotifierItem. Le clic gauche active l'application, le clic droit
ouvre son menu et la flèche donne accès aux icônes en surplus ou passives.
Les applications X11 qui publient des icônes XEmbed utilisent XWayland
et le pont `xembedsniproxy` de Plasma lorsque ces deux composants sont
installés.
