# Vers une vraie distribution

Objectif (2026-12-19) : que Nashi OS devienne une distribution que des inconnus
installent et utilisent, pas un projet qui reste dans l'ombre. Modèles réalistes :
EndeavourOS, Garuda, CachyOS (nées d'Arch, portées par peu de gens, connues pour une
identité forte et une installation qui marche). Pas Ubuntu, Fedora ou Mint, qui ont des
équipes salariées, des miroirs et des années de correctifs de sécurité.

Voir aussi : [ETAT-DES-LIEUX.md](ETAT-DES-LIEUX.md) (le projet tel qu'il est),
[AMELIORATIONS.md](../AMELIORATIONS.md) (la liste de travail).

## Partie B : audit des trous (ce qui est vérifié dans le code)

Lu : `apps/install/nashi-install-run`, `installer.cpp`, `packaging/iso/*`,
`packaging/build-iso.sh`, la CI, le README, `apps/settings/updatesettings.cpp`.

### Installateur

| Sujet | Constat |
|---|---|
| Disque | Efface un **disque entier** (EFI 1 Gio + ext4). Pas de double démarrage, pas de choix de partition. Disque minimum 20 Go. |
| Démarrage | **UEFI seulement** : l'installateur échoue avec `notuefi` en BIOS, alors que l'ISO propose un mode BIOS (`bios.syslinux`). |
| Chargeur | systemd-boot ; une entrée Nashi et une de secours. Aucun autre système détecté dans le menu. |
| Chiffrement | **Aucun** (pas de LUKS). |
| Secure Boot | **Non géré** (README : « Secure Boot must be off »). |
| Sauvegarde et retour arrière | Aucun instantané (retiré le 18 déc., choix assumé : ext4 simple). |
| Swap | **Confirmé absent** : ni partition, ni fichier, ni zram dans le script. |
| Microcode | **Bogue confirmé** : `amd-ucode` et `intel-ucode` sont dans l'ISO, mais les entrées de démarrage (`nashi.conf`, lignes ~455 et ~459) n'ont que `initramfs-linux*.img`, sans `initrd /amd-ucode.img` ni `/intel-ucode.img`. Les correctifs du processeur ne sont pas chargés. |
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
   - Mode BIOS ou message clair qu'il n'est pas géré (et retirer `bios.syslinux` de l'ISO s'il ne l'est pas).
   - Swap (zram par défaut) et microcode ajouté aux entrées de démarrage (bogue confirmé).
2. **Matériel.**
   - NVIDIA : choisir une politique (paquet `nvidia-open`, détecté à l'installation, ou documenté « non géré »).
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
3. Corriger ce qui est un bogue plutôt qu'une absence : microcode absent des entrées de démarrage (confirmé), `bios.syslinux` incohérent avec l'installateur.
4. Regénérer l'ISO et la publier (même en alpha privée) avec somme de contrôle.
5. Plan d'essai matériel sur 5 machines (qui prête quoi).
6. Chantier installateur : double démarrage et LUKS.
