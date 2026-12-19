# Vers une vraie distribution

Objectif (2026-12-19) : que Nashi OS devienne une distribution que des inconnus
installent et utilisent, pas un projet qui reste dans l'ombre. Modèles réalistes :
EndeavourOS, Garuda, CachyOS (nées d'Arch, portées par peu de gens, connues pour une
identité forte et une installation qui marche). Pas Ubuntu, Fedora ou Mint, qui ont des
équipes salariées, des miroirs et des années de correctifs de sécurité.

Voir aussi : [ETAT-DES-LIEUX.md](ETAT-DES-LIEUX.md) (le projet tel qu'il est),
[ROADMAP.md](../ROADMAP.md) (la liste de travail).

## Partie B : audit des trous (ce qui est vérifié dans le code)

Lu : `apps/install/nashi-install-run`, `installer.cpp`, `packaging/iso/*`,
`packaging/build-iso.sh`, la CI, le README, `apps/settings/updatesettings.cpp`.

### Installateur

| Sujet | Constat |
|---|---|
| Disque | Efface un **disque entier** (EFI 1 Gio + ext4). Pas de double démarrage, pas de choix de partition. Disque minimum 20 Go. |
| Démarrage | **UEFI seulement**. En BIOS, l'ISO démarre mais l'installateur le dit dès sa première page et ne va pas plus loin (le script garde sa vérification `notuefi`). Choix assumé (B1.4), écrit dans le README. |
| Chargeur | systemd-boot ; une entrée Nashi et une de secours. Aucun autre système détecté dans le menu. |
| Chiffrement | **Aucun** (pas de LUKS). |
| Secure Boot | **Non géré** (README : « Secure Boot must be off »). |
| Sauvegarde et retour arrière | Aucun instantané (retiré le 18 déc., choix assumé : ext4 simple). |
| Swap | **Confirmé absent** : ni partition, ni fichier, ni zram dans le script. |
| Microcode | **Fausse alerte (corrigé le 2026-12-19)** : je l'avais noté comme bogue. L'initramfs embarque le microcode par le hook `microcode` de mkinitcpio (réglage par défaut d'Arch). L'installateur vérifie maintenant que ce hook est actif et ajoute `initrd /*-ucode.img` aux entrées sinon. À confirmer par un vrai démarrage : `dmesg \| grep microcode`. |
| Hors ligne | Oui : copie du système live (`airootfs.sfs`), sans Internet. Bon point. |
| Journal et erreurs | Bon : étapes, progression, codes d'erreur, `--dry-run`, vérifications avant d'effacer. |
| Essai | Testé sur 2 machines (portable + PC principal). Aucun essai VM voulu. |
| Langues | Choix de langue et de clavier faits ; seules fr et en sont traduites. |

### ISO

- ISO dans `packaging/out/iso` : **12 déc., périmée** (avant Calme, Aura, Atelier, corners).
- README : « **There is no download yet** ». Pas d'ISO publiée, pas de somme de contrôle, pas de signature d'ISO.
- La CI publie un dépôt `[nashi]` signé (bien), mais pas l'ISO.
- Pilotes : `mesa`, `vulkan-radeon`, `vulkan-intel`. **Aucun NVIDIA** (ni propriétaire, ni open-kernel), pas de `xf86-video-*` (inutile sous Wayland). `linux-firmware` et `sof-firmware` présents.
- Noyau : `linux` seul. Pas de `linux-lts` en secours.
- Navigateur : `firefox` dans l'ISO, malgré le commentaire « Nashi n'en a pas ».

### Système installé

- Services activés : NetworkManager, bluetooth, cups, systemd-timesyncd. Pas de pare-feu (`ufw`, `nftables`), pas de `fstrim.timer` ni de `fwupd` trouvés.
- Mises à jour : page Réglages › Mises à jour (`checkupdates`, repli PackageKit). Pas de centre de logiciels. Flatpak est un cas d'usage cité (portails) mais pas installé ni proposé.
- `[nashi]` ajouté à `pacman.conf` avec `Required DatabaseRequired` (bien). `multilib` activé.
- Rolling release Arch : une mise à jour d'Arch peut casser Nashi (KWin, Qt). La CI recompile mais **il n'y a pas de canal de test** avant que les utilisateurs reçoivent le paquet.

### Hors du code

- Pas de site, pas de guide d'installation, pas de forum ou chat, pas de suivi des bogues autre que GitHub.
- Pas de gouvernance : une seule personne, pas de plan de relève.
- Nom « Nashi OS » : marque, domaine et collisions **non vérifiés**.
- Licence : GPL-3 (bien). Pas de politique sur les paquets non libres (firmware, codecs, NVIDIA).
- Accessibilité : Orca non testé, RTL quasi absent (un seul `layoutDirection`).
- Langues : 2 (fr, en).
- Matériel : 2 machines.

## Partie A : plan en trois paliers

### Palier 1 : « Installable par un inconnu » (alpha publique)

Critère de sortie : une personne qui n'est pas toi télécharge l'ISO, l'installe sur
son ordinateur et arrive sur Calme sans aide.

1. **Installateur sûr.**
   - Double démarrage : redimensionner / choisir une partition, laisser l'autre système dans le menu de démarrage.
   - Installation `minimal` finie et essayée.
   - Chiffrement LUKS (au moins en option).
   - Mode BIOS : décidé, UEFI seulement ; l'installateur le dit dès sa première page (B1.4).
   - Swap (zram par défaut) (zram ajouté le 2026-12-19).
2. **Matériel.**
   - NVIDIA : décidé, non géré, comme sur Arch (pilote libre par défaut ; le pilote NVIDIA à installer soi-même) (B1.5).
   - Essais sur au moins 5 machines : Intel, AMD, NVIDIA, portable, tour, Wi-Fi.
3. **Distribution.**
   - ISO à jour, publiée en release GitHub avec SHA256 et signature.
   - Une ISO par trimestre au début, datée (comme EndeavourOS).
   - Dépôt `[nashi]` : ajouter un canal `testing` avant `stable`.
4. **Visage public.**
   - Une page web (même une page GitHub Pages) : captures, téléchargement, installation.
   - Guide d'installation, FAQ, où signaler un bogue.
   - Vérifier le nom, le domaine, les marques.
5. **Langues.** Mécanique de langue, journal en identifiants, 5 ou 6 langues (plan du PDF réduit). Voir `design/nashi-os-multilangues.pdf` et la note de discussion du 19 déc. (source en français ou anglais, langue d'Airi séparée, Weblate ou non).
6. **Docs à jour.** README « There is no download yet » à retirer ; état des lieux à rafraîchir.

### Palier 2 : « Utilisable au quotidien » (bêta)

- Centre de logiciels (Flatpak d'abord, une fenêtre simple dans l'esprit de Calme, ou par la ligne : « installe Firefox »).
- Pilotes graphiques détectés à l'installation.
- Canal `testing` en usage réel ; retour arrière d'une mise à jour qui casse.
- Secure Boot (shim ou clés propres).
- Orca, RTL, clavier dans toutes les langues du palier 1.
- Pare-feu par défaut, `fstrim.timer`, `fwupd`.
- Paquets de langue séparés (`nashi-lang-<code>`) : demande de charger les `.qm` depuis `/usr/share/nashi/i18n/` au lieu de les embarquer.

### Palier 3 : « 1.0 »

- Versions datées, documentation complète, quelques contributeurs.
- Politique de sécurité active (SECURITY.md existe) et de mises à jour.
- Ensuite seulement : voix d'Airi, `llama.cpp`, dissoudre les apps, plus de langues.

## Ce qui se repousse volontairement

Voix locale, `llama.cpp`, « dissoudre les apps » (étapes 1 à 3), Agenda CalDAV, Spatial
phase 4 : ils font vivre la vision mais un inconnu juge d'abord l'installation. À
reprendre après le palier 1, sauf Spatial phase 4 si l'on veut que l'argument principal
(fenêtres qui s'organisent) tienne sans réserve.

## Premiers pas concrets (par ordre)

1. Trancher les décisions ouvertes : source des traductions, langue d'Airi, Weblate, NVIDIA, LUKS dans le palier 1.
2. Vérifier le nom et le domaine.
3. Corriger ce qui est un bogue plutôt qu'une absence : (microcode : fausse alerte, voir plus haut) ; `bios.syslinux` incohérent avec l'installateur.
4. Regénérer l'ISO et la publier (même en alpha privée) avec somme de contrôle.
5. Plan d'essai matériel sur 5 machines (qui prête quoi).
6. Chantier installateur : double démarrage et LUKS.

## Intégration d'archnashi (2026-12-19)

Le script `~/Downloads/archnashi` (post-installation d'Arch avec Plasma) a servi de liste
de contrôle. Repris dans Nashi :

| archnashi | Dans Nashi |
|---|---|
| Couleur, listes détaillées, téléchargements parallèles, multilib | `configure_pacman` (multilib était déjà là) |
| `MAKEFLAGS=-j$(nproc)` | `/etc/makepkg.conf.d/99-nashi.conf` |
| Microcode AMD/Intel | paquets déjà dans l'ISO ; chargement vérifié à l'installation |
| PipeWire (jack, alsa-plugins, ucm-conf, sof-firmware) | ISO : `pipewire-jack`, `alsa-plugins`, `alsa-ucm-conf` ajoutés |
| GStreamer + codecs (`gst-libav`, `gst-plugin-va`…) | ISO |
| `fwupd`, `power-profiles-daemon`, portails GTK, `fastfetch` | ISO |
| Hunspell en/fr, `7zip`, `unrar`, `fuse3`, `bash-completion` | ISO |
| Polices (`ttf-dejavu`, `ttf-liberation`) | ISO ; `noto-fonts` déjà là ; `noto-fonts-cjk` et `ttf-nerd-fonts-symbols-mono` ajoutés (B5.8) ; `noto-fonts-extra` non repris (graisses en plus, pas de langues) |
| `paccache.timer` | activé à l'installation |
| `reflector.timer` | **non repris** : il réécrit la liste de miroirs, à configurer avec soin |
| `ufw` + `earlyoom` | ISO ; `ufw` activé (entrant refusé), `earlyoom` activé |
| `vm.swappiness=10` | **remplacé** par zram + `vm.swappiness=180` (sans swap disque, 10 n'a pas de sens) |
| `fstrim.timer` | activé (absent d'archnashi) |
| Pilotes AMD / Intel (Mesa, Vulkan) | déjà dans l'ISO (`mesa`, `vulkan-radeon`, `vulkan-intel`), pas de détection nécessaire ; `vulkan-icd-loader` et `vulkan-mesa-layers` ajoutés |
| NVIDIA | manuel dans archnashi, **non géré** ici non plus (décidé, B1.5) |
| `yay` (AUR) | **non repris** : compilé depuis l'AUR, impossible hors ligne ; à proposer plus tard (centre de logiciels) |
| Apps KDE (konsole, kate, dolphin…) | **volontairement non reprises** : Nashi a les siennes |
| Pack « courant » (LibreOffice, Discord, VLC…), jeux (Steam, Lutris, Wine…), développement | **non repris dans l'ISO** (poids, choix de l'utilisateur) : candidats au centre de logiciels ou à des « extras » installables depuis la ligne |
| `snapper` | écarté (Nashi reste en ext4 simple, décision du 18 déc.) |
| `GTK_USE_PORTAL=1` | non repris : `kit/gtktheme` et la session gèrent les portails ; à vérifier sur une vraie session |

Rien de ceci n'est encore essayé sur une vraie installation : il faut regénérer l'ISO
(`packaging/build-iso.sh`) et installer sur le portable.
