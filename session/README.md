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
et KScreenLocker de Plasma 6.

La session utilise les polices **Ubuntu** et **Ubuntu Mono** par défaut
(Ubuntu Font Licence 1.0). Sur Arch, installer le paquet
`ttf-ubuntu-font-family` ; sans lui, une police de remplacement est
utilisée.

Ce qui est installé (préfixe `/usr/local` par défaut) :

| Fichier | Emplacement |
|---|---|
| shell | `bin/nashi-desktop` |
| applications | `bin/nashi-places`, `bin/nashi-reader`, `bin/nashi-terminal`, `bin/nashi-settings`, `bin/nashi-store`, et les autres applications de la suite |
| lanceur de session | `bin/startnashi` |
| préparation de session | `libexec/nashi-session-run` |
| superviseur de session | `libexec/nashi-session-supervisor` |
| script KWin | `share/nashi/kwin/nashi-bridge/` |
| schémas de couleurs KDE | `share/color-schemes/Nashi*.colors` |
| licence | `share/licenses/nashi-desktop/LICENSE` |
| entrée de session | `/usr/share/wayland-sessions/nashi.desktop` |
| curseurs Bibata Modern Classic | `share/icons/Bibata-Modern-Classic/` |
| décorations de fenêtre Nashi | `share/aurorae/themes/Nashi/` et `NashiLight/` |

Tout se règle à la configuration :

- `-DCMAKE_INSTALL_PREFIX=/usr` : autre préfixe (paquet de distribution) ;
- `-DNASHI_WAYLAND_SESSIONS_DIR=…` : autre dossier de sessions (par
  défaut `/usr/share/wayland-sessions`) ;
- `DESTDIR=… cmake --install build` : installation dans un dossier
  d'empaquetage.

Et au lancement, par variables d'environnement : `NASHI_SESSION_RUN`
(lu par `startnashi`), `NASHI_BIN` et `NASHI_POLKIT_AGENT` (lus par
`nashi-session-run`), `NASHI_POWERDEVIL` (chemin vers `org_kde_powerdevil`)
et `NASHI_KWIN_SCRIPT` (lu par le shell).

Les schémas de couleurs installés sont appliqués aux applications KDE
quand on change de thème dans Nashi.

### Réglages partagés avec Plasma

Nashi utilise les mêmes composants que Plasma et, par choix, les mêmes
fichiers de configuration. Sur un même compte, un réglage changé dans l'une
des deux sessions vaut donc pour l'autre :

- énergie (`powerdevilrc`) et verrouillage (`kscreenlockerrc`) ;
- disposition et réglage des écrans ;
- fenêtres, veilleuse et règles (`kwinrc`, `knighttimerc`, `kwinrulesrc`) ;
- couleurs des applications (`kdeglobals`).

Les valeurs par défaut propres à Nashi passent par `XDG_CONFIG_DIRS` : un
réglage déjà présent dans `~/.config` reste prioritaire. Pour isoler les
deux bureaux, utiliser un compte différent pour chacun.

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

## Ce que fait la session

`startnashi` lance `kwin_wayland`, qui démarre `nashi-session-run`, qui :

1. importe l'environnement graphique dans D-Bus et systemd --user ;
2. repère les services de session ;
3. démarre le superviseur, qui lance l’agent polkit et le shell.

KWin suit le superviseur. Si le shell s’arrête de façon inattendue, le
superviseur le relance presque aussitôt (100 ms) pendant que les applications
restent ouvertes. S'il retombe, le délai passe à une seconde, puis double
jusqu’à 30 secondes.
Le superviseur gère les auxiliaires jusqu’à la fin de la session et lance
les applications XDG une seule fois, après le premier démarrage du shell.

**Fermer la session** demande aux applications Wayland de fermer leurs
fenêtres, puis arrête le superviseur si KWin confirme la fermeture.

Le shell lui-même :

- charge le script KWin `nashi-bridge` (suivi des fenêtres) et le retire
  en quittant : rien à installer avec `kpackagetool` ;
- expose au script le service `org.nashi.Desktop` (`/KWinBridge`),
  réservé au processus KWin : tout autre appelant reçoit
  « Access denied ». Les commandes de fenêtre (réduire, restaurer,
  fermer) passent en JSON, sans raccourci global intermédiaire ;
- fournit le serveur de notifications (`org.freedesktop.Notifications`) ;
- garde les icônes StatusNotifierItem des applications : « arrière-plan »
  dans la ligne les liste, avec leur menu ;
- ouvre la ligne d'intention avec **Meta** ou **Alt+F1** (voir ci-dessous) ;
- impose le style Qt « Basic » à sa propre interface (le style KDE
  ferait disparaître les icônes), sans changer l'environnement des
  autres applications.

## Raccourci de la ligne

La ligne d'intention s'ouvre en appuyant sur **Meta** seule ou sur **Alt+F1**. Nashi
reprend pour cela l'action standard de KDE « Activate Application Launcher »
(composant `plasmashell`) quand Plasma ne tourne pas : les touches choisies
dans Plasma valent aussi pour Nashi, sans conflit entre les deux sessions.

Un raccourci personnel peut s'y ajouter dans **Nashi Settings →
Raccourcis**. Il n'y en a aucun par défaut. L'ancien `Ctrl+Space` est
libéré au premier démarrage, car c'est la touche de fcitx5 pour basculer
la saisie et KWin l'interceptait. Le réglage est la clé `launcher` du
groupe `[shortcuts]` de `~/.config/Nashi/NashiDesktop.conf`.

Les raccourcis des fenêtres, des bureaux, des captures et des autres
applications se changent dans **Nashi Settings → Raccourcis**, par catégorie.
Des touches déjà prises sont refusées : les retirer d’abord de l’autre action.

## Applications tierces

- **Portails** : Nashi installe deux fichiers, qui font deux choses
  différentes.
  - `nashi-portals.conf` (dans `share/xdg-desktop-portal`) choisit les
    backends. Avec `XDG_CURRENT_DESKTOP=Nashi:KDE`, xdg-desktop-portal le lit
    avant `kde-portals.conf`, qui vient de plasma-workspace et disparaît sans
    Plasma : backend KDE par défaut (sélecteur de fichiers, partage d'écran,
    captures), GTK en repli, KWallet pour le trousseau, notifications par
    Plasma s'il est là, sinon par GTK. Pour vérifier :
    `/usr/lib/xdg-desktop-portal -v -r` affiche
    « Using portal configuration file '…/nashi-portals.conf' for desktop 'nashi' ».
  - `nashi-portal-kde.conf`, installé en surcharge systemd
    `plasma-xdg-desktop-portal-kde.service.d/nashi.conf`, rend le partage
    d'écran possible. Le backend KDE n'expose ScreenCast, les captures, le
    bureau à distance et les raccourcis globaux que si son propre
    environnement contient `XDG_CURRENT_DESKTOP=KDE` exactement ; aucun
    `portals.conf` ne peut l'y obliger. Pour vérifier :
    `busctl --user get-property org.freedesktop.portal.Desktop /org/freedesktop/portal/desktop org.freedesktop.portal.ScreenCast AvailableSourceTypes`
    doit afficher `u 1` ou plus (et non `u 0`).

  Le partage d'écran passe par PipeWire, en visio comme dans OBS (source
  « Capture d'écran (PipeWire) »). Après l'installation, relancer les
  portails : `systemctl --user daemon-reload && pkill -f xdg-desktop-portal`.
- **Sélecteur de fichiers** : la session exporte `GTK_USE_PORTAL=1`.
  Firefox et les applications GTK ouvrent ainsi le sélecteur de KDE, comme
  les Flatpak. Une valeur déjà définie est conservée.
- **Portefeuille KWallet** : il se déverrouille à la connexion si le PAM de
  l'écran de connexion charge `pam_kwallet5` et si son mot de passe est celui
  du compte. Nashi Login Manager le fait par son service PAM `nashi-greeter`
  (`/usr/lib/pam.d`, paquet `kwallet-pam` requis). Avec la connexion
  automatique, aucun mot de passe n'est saisi : KWallet le demande à la
  première utilisation. Nashi lance
  `pam_kwallet_init` en premier parmi les applications au démarrage. Pour
  vérifier :
  `qdbus6 org.kde.kwalletd6 /modules/kwalletd6 org.kde.KWallet.isOpen kdewallet`.
- **Saisie japonaise** : choisir fcitx5 dans Nashi Settings → Clavier et
  souris → Méthode de saisie. KWin le lance, et les applications Wayland l'utilisent
  directement. Pour les applications XWayland, la session exporte
  `XMODIFIERS=@im=fcitx` (ou `@im=ibus`) quand KWin lance l'une de ces
  méthodes. Le message `kwin_virtualkeyboard: Input method is trying to
  show itself but without a context` du journal est sans conséquence :
  fcitx5 demande à s'afficher alors qu'aucun champ de texte n'a le focus.

## Matériel et raccourcis

**Nashi Shot** capture tous les écrans, l’écran actuel, la fenêtre active,
une fenêtre désignée d’un clic ou une zone. Il s’ouvre depuis la ligne
(« capture ») ou au clavier :

| Touches | Action |
|---|---|
| Impr écran | tous les écrans |
| Meta+Maj+S, Meta+Maj+Impr | zone |
| Meta+Impr | fenêtre active |
| Maj+Impr | enregistrer sans ouvrir de fenêtre |

En ligne de commande : `nashi-shot --help`. Spectacle n’est plus
nécessaire ; s’il reste installé, il garde ces touches.

Les touches de luminosité passent par PowerDevil et le contrôle éphémère
affiche le niveau reçu. Les touches multimédia pilotent le lecteur MPRIS actif.
La touche de coupure du micro bascule la sourdine de l’entrée audio par
défaut via `pactl` et affiche son état après confirmation.

Dans **Réglages → Bluetooth**, **Appairer** ouvre la confirmation ou la
saisie du code lorsque BlueZ le demande. Pour un clavier qui attend un
code, le dialogue affiche le code à saisir sur le périphérique.

## Fichiers, terminal et presse-papiers

**Lieux** (les fichiers) et **Terminal** s'ouvrent depuis la ligne
(« lieux », « terminal »). Lieux affiche jusqu’à quatre dossiers à
la fois. La recherche et la barre de chemin agissent sur la vue
sélectionnée. Dans le menu du dossier, **Ouvrir dans Nashi Terminal**
démarre un shell dans ce dossier.

Avec `udisks2` et l’agent polkit de la session, les volumes des clés USB et
disques amovibles apparaissent dans la barre latérale. Cliquer sur un volume
non monté l’ouvre après le montage. Son menu **⋯** permet de le démonter ou
d’éjecter le disque lorsque le matériel le permet. L’éjection démonte les
volumes affichés du même disque avant de demander son retrait à UDisks.

Le menu de Lieux contient **Monter les supports au branchement**.
L’option est désactivée par défaut. Une fois activée dans la session Nashi,
elle s’applique aux supports branchés ensuite, même lorsque Lieux est fermé.

Lieux propose les verbes **compresse** et **extrais ici**
(voir ci-dessous). Pour accéder à un partage, utiliser **Se connecter à un serveur…**
ou saisir `smb://serveur/partage` ou `sftp://utilisateur@serveur/dossier`
dans la barre d’adresse (**Ctrl+L**). Ces protocoles nécessitent les workers
SMB et SFTP de KIO, fournis par `kio-extras` sur Arch.

Les copies et déplacements vers des dossiers indépendants peuvent avancer
en parallèle. Le bouton **Transferts** affiche leur progression et permet
de les annuler individuellement. En cas de conflit, le dialogue propose de
remplacer, renommer ou ignorer les éléments. **Ctrl+Z** annule la dernière
opération enregistrée. Un transfert qui a remplacé un fichier et la
suppression définitive avec **Maj+Suppr** sont irréversibles.

Nashi Terminal démarre le shell interactif indiqué par `$SHELL`. Les
réglages du terminal permettent de choisir le shell des nouveaux onglets,
la taille du texte, la longueur du défilement et les notifications de
sonnerie. Chaque shell utilise son historique natif.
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


« presse-papiers » dans la ligne liste les derniers textes copiés dans la
session Nashi (Nashi en garde 25). Le raccourci est **Meta+V** s’il est
libre. Choisir une entrée la remet dans le presse-papiers.

## Archives

Lieux ouvre, extrait et crée les archives par libarchive, sans Ark : zip, tar (gz,
bz2, xz, zst), 7z, iso, cpio et rar en lecture. On y entre comme dans un dossier ;
les verbes **compresse** et **extrais ici** font le reste.

Les archives zip ou 7z protégées demandent leur mot de passe. L'extraction
n'écrase jamais un fichier existant, refuse les chemins absolus, les `..` et
les liens qui sortent du dossier (`tst_archive`), et une archive en cours
d'écriture porte l'extension `.part` jusqu'à sa fin.

## Disques

Lieux montre les disques, leurs partitions et l'espace
occupé, et agit par UDisks2 (D-Bus) : monter, démonter, renommer, formater
(ext4, FAT32, exFAT, NTFS, Btrfs, XFS, F2FS, swap, avec écrasement des
données en option), vérifier et réparer un système de fichiers, créer ou
supprimer une partition, effacer un disque pour une nouvelle table (GPT ou
MBR), éjecter ou éteindre. L'état SMART (santé, température, heures
d'utilisation) s'affiche quand le disque le donne. Polkit demande le mot de
passe à l'agent de la session ; les volumes montés sur `/`, `/boot`, `/efi`,
`/home`, `/usr`, `/var`… ne peuvent être ni démontés, ni formatés, ni supprimés.
Les partitions que UDisks masque (EFI…) restent visibles, pour que leur place
ne passe pas pour de l'espace libre.

## Clé USB

Lieux écrit une image (ISO hybride de distribution,
`.img`) sur une clé, ou la formate :

- l'écriture ouvre le disque par `OpenDevice` d'UDisks : pas besoin d'être
  root, et rien n'est lancé avec des droits étendus ; la clé est démontée
  avant, puis relue et comparée octet par octet si l'option est cochée ;
- seuls les supports USB et cartes mémoire qui ne servent pas au système sont
  proposés comme cible ; la clé doit être au moins aussi grande que l'image ;
- une ISO sans secteur de démarrage (ISO de Windows) est signalée : copiée
  telle quelle, elle ne démarre pas ; une image compressée (`.gz`, `.xz`,
  `.zst`, `.zip`) est refusée tant qu'elle n'est pas décompressée ;
- **Formater** efface la clé, crée une table MBR ou GPT et une partition
  FAT32, exFAT, NTFS ou ext4, avec le nom choisi.

La copie, la relecture et l'analyse des images sont testées sur de simples
fichiers (`tst_disks`), jamais sur un vrai disque.

## Torrent

**Torrent** (`nashi-torrent [liens magnet ou fichiers .torrent]`) télécharge
avec libtorrent, d'après la maquette 1.3.5 : filtres Tous, En cours, En
pause, Terminés, pause, reprise et retrait (avec ou sans les fichiers).

- les fichiers vont dans le dossier Téléchargements, ou celui choisi par le
  menu ; la liste et l'avancement sont repris au lancement suivant ;
- un transfert terminé s'arrête, sauf « Partager après le téléchargement » ;
- un lien ou un fichier ouvert depuis une autre application est confirmé
  avant l'ajout ; une seule fenêtre à la fois ;
- fermer la fenêtre arrête les transferts jusqu'au lancement suivant.

Elle n'est compilée que si `libtorrent-rasterbar` et `boost` sont installés.
`tst_torrent` fait un vrai transfert entre deux sessions locales.

## Moniteur système

Le moniteur vit dans la ligne.
« cpu » ou « la machine » montre l’ensemble (un mot, puis une ligne par
ressource), et chaque ligne ouvre son détail :

| Dans la ligne | Ce qui s’affiche |
|---|---|
| « processeur » | modèle, cœurs, fréquence, température, charge, durée depuis l’allumage |
| « mémoire » | utilisée, disponible, en cache, échange |
| « gpu », « carte graphique » | carte, mémoire vidéo, température, consommation, ventilateur, fréquence (pilotes qui publient `gpu_busy_percent`, comme AMD) |
| « usage des disques » | chaque disque : lecture, écriture, place libre |
| « débit » | chaque lien Ethernet ou Wi-Fi, et l’adresse |
| « processus », « qu’est-ce qui rame » | les programmes qui pèsent le plus ; un clic en arrête un, après confirmation |

Tout n’est mesuré que le temps qu’un de ces contrôles est montré. Les
programmes dont la session dépend (KWin, le bureau, PipeWire…) ne
s’arrêtent pas d’ici.

## Énergie et verrouillage

Dans **Nashi Settings → Énergie**, les délais d’atténuation et d’extinction
de l’écran, l’action après inactivité et l’action du capot se règlent par
profil PowerDevil, sur secteur, sur batterie ou quand la batterie est
faible. Les modes de puissance sont proposés lorsque le service les expose.

Le verrouillage de KWin s’utilise depuis le menu **Session** de la barre
du haut ou la page **Énergie**. Sa section **Verrouillage** règle le délai
d’inactivité, le verrouillage à la veille (activé par défaut par
KScreenLocker), le délai avant de demander le mot de passe et le fond. Nashi demande aussi à logind de verrouiller sa session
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
module NetworkManager correspondant.

**Imprimantes** passe par libcups : ajout d’une imprimante trouvée ou saisie
par son adresse, imprimante par défaut, pause, page de test, suppression et
file d’impression. Le service CUPS doit être démarré, et la gestion des
imprimantes demande un compte du groupe d’administration de CUPS (`wheel`
ou `sys`).

**Mises à jour** mène au Store, qui met à jour le système et les
applications sans terminal. Nashi cherche une fois par jour avec
`checkupdates` et prévient au plus une fois par semaine.

## Applications au démarrage

Dans **Nashi Settings → Démarrage**, chaque application lancée à la
connexion a son interrupteur. On peut aussi y ajouter une application ou un
script, ou le retirer. Les changements valent à la prochaine connexion.

Nashi lit les fichiers `.desktop` dans `${XDG_CONFIG_HOME:-~/.config}/autostart`
et dans les dossiers `autostart` des répertoires de `XDG_CONFIG_DIRS`
(`/etc/xdg` par défaut). Une entrée personnelle de même nom a priorité,
y compris avec `Hidden=true`. Les règles `OnlyShowIn` et `NotShowIn`
s'appliquent à l'identité **Nashi**. Les entrées réservées à Plasma
restent dans Plasma, et les services déjà pris en charge par la session
gardent leur démarrage propre. `NASHI_SKIP_AUTOSTART=1` désactive le
lancement des applications pour un essai de session.

## Écrans de connexion et de verrouillage

Nashi fournit son écran de verrouillage (`data/lockscreen/org.nashi.shell`,
choisi par `PLASMA_DEFAULT_SHELL` dans `startnashi`) : KScreenLocker charge
par défaut celui de `plasma-desktop` et, sans lui, affiche son écran de
secours (fond bleu), vu sur du matériel réel sans `plasma-desktop`. Il suit
la maquette « Nashi Lock » ; ses boutons réseau et alimentation viennent du
module QML `org.nashi.lock` (`data/lockscreen/module`), sans lequel le
déverrouillage fonctionne quand même (`tst_lockscreen`). Son fond est celui
de nuit, comme la connexion (`NNight.qml`), ou l'image choisie dans **Nashi Settings →
Énergie**, où se règle aussi le verrouillage.

L'écran de connexion est **Nashi Login Manager** (`apps/greeter`, paquet
`nashi-greeter-git`), au-dessus de `greetd`, qui vérifie le mot de passe et
ouvre la session. L'ISO et l'installateur l'activent. Sur une Arch déjà
installée :

    sudo pacman -S nashi-greeter-git
    sudo systemctl enable --force nashi-login

puis redémarrer. `--force` remplace le gestionnaire de connexion déjà activé.
En cas de problème, ouvrir un autre terminal (**Ctrl+Alt+F3**) et réactiver
l'ancien avec `sudo systemctl enable --force <service>`.

La connexion automatique, le compte et la session proposés, l'horloge et le
fond se règlent dans **Nashi Settings → Démarrage**. Ils sont écrits dans
`/etc/greetd` par `nashi-login-config`, après le mot de passe demandé par
polkit. Changer d'utilisateur sans fermer la session n'est pas possible.

Le menu **Session** propose le verrouillage, la veille et l’hibernation
selon les capacités annoncées par le système. KScreenLocker applique les
réglages d’inactivité et de verrouillage avant la veille. Lors d’une
extinction ou d’un redémarrage depuis Nashi, KWin demande aux applications
Wayland de fermer leurs fenêtres avant l’appel à logind.

## Curseurs et décorations de fenêtre

À la connexion, Nashi charge les curseurs Bibata Modern Classic (GPL-3.0,
voir `data/themes/cursor/README`) et ses barres de titre Aurorae. Le thème s'applique aux fenêtres décorées par KWin. Les
applications qui dessinent leur propre barre de titre gardent leur style.
Les réglages de thème, polices comprises, sont chargés uniquement dans la
session Nashi. Une police choisie par l'utilisateur reste prioritaire.
`NASHI_USE_SYSTEM_THEME=1` permet de démarrer la session avec ses thèmes
système.

## Style des applications Qt et KDE

Les applications Qt Widgets et Kirigami tierces (Dolphin, Kate, Okular…)
utilisent le style « Nashi » (`style/`) à la place de Breeze : un plugin
Qt sur la base de Fusion, qui fait partie de Qt, avec les formes de
NashiKit (contrôles arrondis, menus arrondis, accent sur le bouton par
défaut, barres de défilement fines). Les couleurs viennent du schéma
NashiDark ou NashiLight. Le plugin s'installe dans
`lib/qt6/plugins/styles` ; sous `/usr/local`, la session ajoute ce dossier à
`QT_PLUGIN_PATH`. Sans le plugin, la session revient à Breeze. Pour
essayer une application hors de la session :
`QT_PLUGIN_PATH=/usr/local/lib/qt6/plugins QT_STYLE_OVERRIDE=Nashi dolphin`.

Le thème d'icônes « Nashi » (`data/themes/icons/generate.py`) dessine les
dossiers, les types de fichiers et les actions courantes (enregistrer,
copier, annuler, rechercher, zoom, navigation, lecture, mise en forme…) au
trait de NashiKit ; KDE les recolore selon le thème clair ou sombre. Les
icônes qu'il n'a pas viennent de Breeze, puis d'Adwaita et de hicolor.
Breeze reste installé de toute façon : KWin dépend du paquet `breeze` et
KDE Frameworks (kiconthemes) de `breeze-icons`.

### Applications GTK et Firefox

Le thème GTK « Nashi » (nuit) et « NashiLight » (jour), dans
`data/themes/gtk/` (regénéré par `generate.py`, couleurs de `kit/Theme.qml`),
habille les applications GTK 3 et 4 comme le style Qt habille celles de KDE :
papier et encre, traits fins, bouton principal cerclé de lumière. Il s'installe
dans `share/themes`. Le shell le nomme dans `gtk-3.0/settings.ini`,
`gtk-4.0/settings.ini` et `gsettings` au démarrage de la session et à chaque
changement de thème, sans toucher aux autres réglages du fichier. Firefox en
reprend les couleurs avec son thème « Système ».

Firefox reçoit en plus une feuille de style Calme (`data/themes/firefox/`),
copiée au démarrage de la session dans ses profils (`chrome/userChrome.css` et
`userContent.css`, avec la préférence qui les fait lire dans `user.js`). Un
profil qui a déjà sa propre feuille n'est pas touché. Pour figer celle de
Nashi à ta façon, retire sa première ligne ; pour t'en passer, remplace les
deux fichiers par des fichiers vides. Un profil neuf n'existe qu'après le
premier lancement de Firefox : le style arrive à la session suivante. Les applications libadwaita
(GNOME) dessinent leur propre style : elles n'en prennent que les couleurs
(`~/.config/gtk-4.0/colors.css`, écrit par kde-gtk-config).

### LibreOffice

`data/themes/libreoffice/nashi.xcd` s'installe dans `share/registry` de LibreOffice
(`/usr/lib/libreoffice`, ou `-DNASHI_LIBREOFFICE_DIR=`) : une seule barre d'outils, ni
règles, ni volet latéral, ni écran de premier lancement, ni ouverture agrandie, et la page
sombre la nuit. Ce
sont des valeurs par défaut : un choix fait dans LibreOffice passe avant, et un profil
qui a déjà ses barres les garde. Les couleurs et les formes viennent du style Qt
« Nashi », qui donne aussi à LibreOffice le ton autour de la page ; la session exporte
`SAL_USE_VCLPLUGIN=kf6`, sans quoi LibreOffice prendrait son interface GTK. Pour revenir aux
barres d'origine : Affichage › Interface utilisateur. La version Flathub ne lit pas ce
fichier.

## Icônes d'applications

« arrière-plan » dans la ligne liste les applications qui publient une
icône StatusNotifierItem ; en choisir une l'ouvre (ou ouvre son menu, quand
l'icône n'est qu'un menu). « quitter », à côté, choisit l'entrée « Quitter »
de son menu, et montre ce menu quand elle n'en a pas.
Les applications X11 qui publient encore des icônes XEmbed (anciennes
applications GTK2, Wine…) passent par XWayland et le pont `xembedsniproxy`.
Ce pont est facultatif : il vient de plasma-workspace, et sans lui ces
icônes n'apparaissent simplement pas ; le journal le signale une fois au
démarrage. Les applications actuelles (Qt, GTK3/4, Electron, Steam…)
publient des StatusNotifierItem et n'en ont pas besoin.
`NASHI_XEMBED_PROXY` donne un autre chemin, ou `0` pour ne pas le lancer.
