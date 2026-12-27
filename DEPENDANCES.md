# Dépendances de Nashi DE

Liste établie à partir des `CMakeLists.txt`, des scripts de
session (`session/`), des programmes lancés et des services D-Bus appelés
par le code. Noms des paquets Arch ; versions du
2026-12-24 : KWin 6.8.4, KDE Frameworks 6.33, Qt 6.12.

- **Obligatoire** : sans elle, Nashi ne compile pas ou la session ne démarre pas.
- **Facultative** : sans elle, la session démarre ; seule la fonction
  indiquée manque ou se replie.

Ce qui, chez KWin et KDE, peut casser d'une version à l'autre (API non
publiques, formats de config) : [docs/FRICTIONS-KWIN-KF6.md](docs/FRICTIONS-KWIN-KF6.md).

## Compilation

### Obligatoires

| Paquet | Utilisé pour |
|---|---|
| `cmake`, `pkgconf`, compilateur C++20 | construction ; C++20 pour les en-têtes de libkscreen |
| `python` | génération du thème d'icônes Nashi (`data/themes/icons/generate.py`) |
| `qt6-base` (≥ 6.5) | Core, Gui, Widgets, DBus, Concurrent, Network |
| `qt6-declarative` | Quick, QuickControls2, Qml |
| `extra-cmake-modules`, `vulkan-headers` | trouver KWin pour compiler l’effet `nashi-corners` |
| `qt6-tools` | LinguistTools : compilation des traductions (`lrelease`, `lupdate`) |
| `kconfig`, `kcoreaddons`, `kcalendarcore`, `kservice`, `kio`, `kglobalaccel`, `kguiaddons`, `solid` | KDE Frameworks |
| `libkscreen` | écrans (shell et Réglages › Affichage) |
| `layer-shell-qt` | surfaces du shell Calme (la ligne, le bord du haut, les coins du bas, l'écran de repos, le contrôle éphémère) ; module QML chargé au lancement, cherché par CMake pour qu'un oubli bloque la compilation |
| `libcups` (paquet `cups` sur Arch) | Réglages › Imprimantes |
| `libarchive` | les archives de Lieux (entrer, compresser, extraire) ; les pages `.odt` et tableaux `.ods` de l’Atelier |
| `libvterm` (≥ 0.3) | Nashi Terminal |

### Facultatives

| Paquet | Sans lui |
|---|---|
| `qt6-webengine` (Qt PDF) | `nashi-reader` (le Lecteur) n’est pas compilé (obligatoire dans le paquet Arch) |
| `firefox` (facultatif) | pas de navigateur : la ligne ouvre les sites avec celui par défaut, s'il y en a un |
| `qt6-multimedia` | `nashi-reader` (le Lecteur) n’est pas compilé (obligatoire dans le paquet Arch) |
| `libtorrent-rasterbar` et `boost` (en-têtes, seulement à la compilation) | `nashi-torrent` n'est pas compilé (obligatoire dans le paquet Arch) |
| `appstream-qt` et `flatpak` (libflatpak) | `nashi-store` (le Store) n’est pas compilé (obligatoires dans le paquet Arch) |
| `kcolorscheme` | seulement pour les tests (`tst_colorscheme`) |

Les tests (`NASHI_BUILD_TESTS`, activé par défaut) demandent aussi le module
Qt Test, fourni par `qt6-base`.

## Exécution

### Obligatoires

| Paquet | Rôle |
|---|---|
| `kwin` | compositeur ; lance `kwin_wayland`, KScreenLocker et `kglobalacceld`. Ses en-têtes compilent l'effet `nashi-corners`, à recompiler à chaque nouvelle version de KWin (la CI le voit avec `packaging/built-against.sh`). Tire `kscreenlocker`, `breeze`, `aurorae`, `kirigami` (sélecteur Alt+Tab) et `libplasma` |
| `kscreenlocker` | verrouillage (tiré par KWin) |
| `kglobalacceld` | raccourcis globaux (tiré par KWin) |
| `layer-shell-qt` | surfaces du shell Calme (`import org.kde.layershell`), voir Compilation |
| `qt6-wayland` | `QT_QPA_PLATFORM=wayland` (fourni par `qt6-base` sur Arch) |
| `qt6-svg` | icônes SVG du thème Nashi et des applications |
| `systemd` (logind, `locale1`, `timedate1`) | session, veille, extinction, Réglages › Langue |
| `dbus` | bus de session et système |
| `polkit` et `polkit-kde-agent` | fenêtre de mot de passe : montage des disques, comptes, connexion, fuseau horaire. Sans agent, ces actions échouent |
| `kservice` et `kconfig` | `kbuildsycoca6` (Lieux, après un changement d'application par défaut) et `kreadconfig6` (méthode de saisie) |
| `breeze-icons` | icônes absentes du thème Nashi (tiré par kiconthemes) |
| `libpulse` (`pactl`) avec PipeWire ou PulseAudio | volume, micro, touches multimédia |
| `pacman-contrib` et `fakeroot` | `checkupdates` : la recherche quotidienne des mises à jour par le Store (sans `fakeroot`, elle échoue) |
| `noto-fonts-cjk` | chinois, japonais et coréen, dans toutes les langues (≈ 300 Mo) ; sans lui, des carrés vides |
| `xdg-user-dirs` | dossiers personnels (Documents, Téléchargements, Images, Musique, Vidéos), créés à la connexion par son entrée « autostart » |
| `ttf-ubuntu-font-family` | police de Nashi (Ubuntu et Ubuntu Mono), demandée par son nom |
| `fastfetch` | le logo et « Nashi OS » dans le terminal (`data/fastfetch`) |

### Facultatives

| Paquet | Sans lui |
|---|---|
| `xorg-xwayland` | pas d'applications X11 ; `startnashi` lance KWin sans `--xwayland` |
| `powerdevil` | Nashi prend le relais (touches de luminosité, écran éteint et veille après l'inactivité, modes de `power-profiles-daemon`) ; perdus : l'atténuation et l'action du capot (logind la garde). **Tire `plasma-workspace`** |
| `xdg-desktop-portal` et `xdg-desktop-portal-kde` | pas de sélecteur de fichiers pour Firefox et les Flatpak, pas de partage d'écran. **`xdg-desktop-portal-kde` tire `plasma-workspace`** ; `xdg-desktop-portal-gtk` sert de repli |
| `pipewire` | pas de partage d'écran |
| `plasma-workspace` | pas de `xembedsniproxy` (icônes XEmbed des vieilles applications X11) ni de `plasma-integration` (`QT_QPA_PLATFORMTHEME=kde` : couleurs et dialogues KDE dans les applications tierces) |
| `qqc2-desktop-style` | `QT_QUICK_CONTROLS_STYLE=org.kde.desktop` sans effet pour les applications Kirigami tierces (tiré par `plasma-integration`) |
| `greetd` (tiré par le paquet `nashi-greeter-git`) | pas de Nashi Login Manager ; un autre gestionnaire de connexion convient, mais Réglages › Démarrage › Écran de connexion ne règle que celui de Nashi |
| `plymouth` | pas d'écran de démarrage et d'arrêt Nashi (`nashi-boot-splash enable`) |
| `networkmanager` (`nmcli`) | pas de réseau ni de Wi-Fi dans le shell et Réglages ; VPN : modules `networkmanager-openvpn`, etc. |
| `bluez` | pas de Bluetooth |
| `libreoffice-fresh` ou `-still` | les tableaux de l’Atelier ne s’exportent pas (Excel, PDF, CSV) |
| `archlinux-appstream-data` | le Store ne connaît pas les logiciels des dépôts d’Arch (Flathub reste) |
| `flatpak` (dépôt Flathub, fourni par le paquet d’Arch) | le Store n’installe rien depuis Flathub |
| `base-devel` | le Store l’installe lui-même la première fois qu’il construit un logiciel de l’AUR (`makepkg` vient de `pacman`) |
| `udisks2` | Lieux ne montre ni clé ni disque, et ne peut ni graver ni formater |
| `dosfstools`, `exfatprogs`, `ntfs-3g`, `xfsprogs`, `btrfs-progs`, `f2fs-tools` | Lieux ne propose pas de formater dans le système de fichiers correspondant (ext4 vient de `e2fsprogs`, déjà présent) ; la liste vient d'UDisks, qui n'offre que ce qu'il sait créer |
| `accountsservice` | Réglages › Compte vide |
| `cups` (service démarré) | pas d'imprimantes ; `lp` et `lpstat` pour imprimer depuis le Lecteur |
| `kio-extras` | pas de partages SMB ni SFTP ni de vignettes d’images dans Lieux (corbeille et fichiers locaux viennent de `kio`) |
| `kdegraphics-thumbnailers` | les PDF n’ont pas de vignette dans Lieux : une feuille avec « pdf » |
| `ffmpegthumbs` | les films n’ont pas de vignette dans Lieux |
| `kwallet-pam` | KWallet n'est pas déverrouillé à la connexion |
| `fcitx5` ou `ibus` | pas de méthode de saisie ; Nashi OS installe fcitx5 avec Mozc, pinyin, chewing et hangul, activé par l'installateur pour le japonais, le chinois et le coréen |
| `iio-sensor-proxy` | pas de rotation automatique (tiré par KWin) |
| `qt6-multimedia-ffmpeg` | le Lecteur ne lit aucun film |
| `ttf-nerd-fonts-symbols-mono` | symboles des invites (starship, powerline) en carrés dans Nashi Terminal |

Le curseur Bibata Modern Classic, les décorations Aurorae, les schémas de
couleurs, le style Qt et le thème d'icônes Nashi sont installés par Nashi.

## Ce qui tire Plasma

- `plasma-desktop` : **aucune** dépendance de Nashi ne le demande.
- `plasma-workspace` n'est demandé ni par Nashi, ni par KWin, ni par
  KScreenLocker. Il arrive par deux paquets facultatifs : `powerdevil` et
  `xdg-desktop-portal-kde`.
- `libplasma` et `plasma-activities` arrivent par KWin, KScreenLocker et
  PowerDevil : ce sont des bibliothèques, pas le bureau.

Une installation sans `plasma-desktop` est donc possible avec toutes les
fonctions. Une installation sans `plasma-workspace` est possible aussi
(Arch ordinaire, `tools/test/install-arch.sh minimal`) : sans PowerDevil, Nashi prend les
touches de luminosité, éteint l'écran et met en veille après l'inactivité
(réglages de powerdevilrc, page Énergie) et choisit les modes de
`power-profiles-daemon`. Restent perdus : le partage d'écran par le
portail KDE et l'atténuation de l'écran.

## Paquets d'une installation complète

    sudo pacman -S --needed cmake extra-cmake-modules vulkan-headers pkgconf python qt6-base qt6-declarative qt6-tools \
        qt6-svg qt6-webengine qt6-multimedia qt6-multimedia-ffmpeg \
        kconfig kcoreaddons kcalendarcore kservice kio kio-extras kglobalaccel kguiaddons \
        solid kcolorscheme libkscreen layer-shell-qt \
        kwin kscreenlocker polkit-kde-agent powerdevil \
        xdg-desktop-portal-kde xorg-xwayland pipewire libpulse \
        networkmanager bluez udisks2 accountsservice cups libarchive \
        libvterm libtorrent-rasterbar boost pacman-contrib fakeroot kwallet-pam \
        appstream-qt archlinux-appstream-data flatpak \
        ttf-ubuntu-font-family noto-fonts-cjk \
        xdg-user-dirs fastfetch

Sans Plasma : retirer `powerdevil` et `xdg-desktop-portal-kde`, ajouter
`xdg-desktop-portal-gtk`.
