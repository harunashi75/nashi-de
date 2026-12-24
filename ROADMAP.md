# Feuille de route Nashi OS

Mise à jour le **2026-12-20**. C'est **la liste complète et unique** de ce qu'il reste à
faire : chaque point a un numéro, qu'on cite dans les commits (« A2 », « B5.3 »).

**Objectif** : que Nashi OS devienne une vraie distribution, que des inconnus
installent et utilisent (modèles : EndeavourOS, Garuda, CachyOS). Nashi DE reste
installable sur une Arch ordinaire.

## Comment lire et suivre

- `[ ]` à faire · `[~]` en cours · `[x]` fait (une ligne faite et validée est retirée,
  sa trace reste dans le [CHANGELOG](CHANGELOG.md) et dans Git).
- **Taille** : **S** (une séance), **M** (quelques séances), **L** (un gros chantier).
- **[T]** = à essayer sur la vraie machine (fait mais pas validé).
- **[D]** = décision à prendre avant de coder.
- Contexte : [docs/ETAT-DES-LIEUX.md](docs/ETAT-DES-LIEUX.md) (le projet tel qu'il est),
  [docs/VERS-UNE-DISTRO.md](docs/VERS-UNE-DISTRO.md) (l'audit et les trois paliers),
  [ARCHITECTURE.md](ARCHITECTURE.md), [DEPENDANCES.md](DEPENDANCES.md).
- L'ancienne liste d'améliorations est remplacée par ce fichier
  (`git show 2a00314:AMELIORATIONS.md`).

## Vue d'ensemble

| Étape | But | Critère de sortie |
|---|---|---|
| **A** | Valider l'ISO du 19 déc. | L'installation tient sur le portable |
| **B** | **Palier 1** : installable par un inconnu (alpha publique) | Quelqu'un d'autre installe sans aide |
| **C** | **Palier 2** : utilisable au quotidien (bêta) | Une semaine d'usage sans retour au terminal |
| **D** | **Palier 3** : 1.0 | Versions datées, doc complète, contributeurs |
| **E** | La vision (Airi, voix, surfaces) | Après le palier 1, au rythme voulu |
| **F** | Ménage et dette | En continu |
| **G** | Essais **[T]** | À chaque session sur la machine |

---

## A. Valider l'ISO du 19 décembre (tout de suite)

Elle contient les changements d'archnashi (zram, ufw, earlyoom, timers, codecs…).

- [ ] **A3 [T] · S** Son (PipeWire + JACK), vidéo (codecs GStreamer), Bluetooth, Wi-Fi,
      impression, `fwupdmgr get-devices`, `powerprofilesctl`.
- [ ] **A4 [T] · S** Ufw : vérifier que ça ne gêne ni le Torrent (connexions entrantes),
      ni le partage SMB/SFTP de Lieux, ni Discord/Steam. Ouvrir ce qu'il faut.

## B. Palier 1 : installable par un inconnu

### B1. Installateur

- [~] **B1.1 [T] · L** **Double démarrage** : fait le 2026-12-19, à essayer sur une vraie
      machine avec Windows (ou un autre Linux). L'installateur propose, sur un disque
      GPT : « dans l'espace libre » (par défaut s'il y a 21 Go), « à la place de
      <partition> » ou « tout le disque ». La partition EFI de l'autre système est
      gardée (/efi), Nashi met son noyau sur une partition XBOOTLDR à lui (/boot) ;
      Windows apparaît seul dans systemd-boot, GRUB/shim d'un autre Linux reçoit une
      entrée. Testé sur images disque (`tests/tst_install_partitions.sh`).
      Reste : **redimensionner** une partition (Windows : la réduire d'abord depuis
      « Gestion des disques ») ; l'horloge de Windows (heure locale) contre l'UTC de
      Linux.
- [~] **B1.2 [T] · M** **Chiffrement du disque (LUKS)** : fait le 2026-12-19, à essayer sur
      le portable. Interrupteur « chiffrer le système » à l'étape disque, phrase secrète
      tapée deux fois ; la racine est en LUKS2 (`/boot` reste en clair), la phrase passe
      par l'entrée standard, jamais par la config. Le crochet `sd-encrypt` (ou `encrypt`)
      est ajouté avant `filesystems` par `/etc/mkinitcpio.conf.d/nashi-encrypt.conf`, et
      l'entrée de démarrage reçoit `rd.luks.name=` (ou `cryptdevice=`). Testé :
      crochets (`tests/tst_install_partitions.sh`), phrase absente de la config.
      Reste : vérifier sur une vraie machine que la phrase est demandée par le splash.
- [~] **B1.3 [T] · M** **Installation `minimal`** (« version légère »), sans
      `plasma-workspace` : faite le 2026-12-19, à essayer sur le portable.
      L'installateur propose « version légère » à l'étape disque : PowerDevil, le portail
      KDE et `plasma-workspace` sont retirés (`pacman -Rns`). Ce qui manquait, Nashi le
      fait lui-même quand PowerDevil n'est pas installé : touches de luminosité,
      extinction de l'écran et veille après l'inactivité (mêmes réglages, powerdevilrc),
      modes de puissance par power-profiles-daemon (page Énergie et profil
      secteur/batterie). Le capot reste à logind. Testé : `tst_powerpolicy`,
      `tst_install_partitions.sh`. Perdu : le partage d'écran (portail KDE),
      l'atténuation de l'écran. Reste : l'essayer (`tools/test/check-session.sh`).
- [x] **B1.4 [D]** **BIOS** : décidé le 2026-12-19, **UEFI seulement**. L'ISO démarre
      aussi en BIOS (syslinux) pour essayer Nashi, mais l'installateur le dit dès sa
      première page (« suivant » bloqué, comment passer en UEFI), au lieu d'échouer
      après les six questions. Écrit dans le README ; à reprendre sur la page de
      téléchargement (B4).
- [x] **B1.5 [D]** **NVIDIA** : décidé le 2026-12-19, **non géré**, comme sur Arch : la
      carte marche avec le pilote libre (nouveau, dans le noyau et Mesa) ; qui veut le
      pilote NVIDIA l'installe lui-même (wiki d'Arch). Écrit dans le README. Pas de
      carte NVIDIA pour essayer : à revoir plus tard si quelqu'un s'en occupe.
- [~] **B1.6 [T] · M** **Choix plus fin** : fait le 2026-12-19, à essayer sur le portable.
      À l'étape disque, « plus de choix… » ouvre : le **/home à garder** (une partition
      ext4 ou xfs d'avant, jamais formatée, montée après la copie du live ; le dossier
      du même compte est repris, sans /etc/skel) et la version légère (B1.3). Le
      système reste en ext4 (voir Décisions : pas de btrfs ni d'instantanés).
      Testé : `tst_install`. Reste : l'essayer avec un /home gardé.
- [ ] **B1.7 · S** « Changer d'utilisateur » : greetd n'ouvre pas de seconde session ;
      à revoir avec Nashi Login Manager.

### B2. Matériel

- [ ] **B2.1 [T] · L** Essais sur **5 machines** au moins : Intel, AMD, NVIDIA, portable,
      tour, Wi-Fi (faire la liste de qui prête quoi).
- [ ] **B2.2 · M** Un tableau « matériel testé » dans le README (machine, ce qui marche).
- [ ] **B2.3 [T] · S** Écrans HiDPI, deux écrans, veille et réveil, batterie.

### B3. Distribution

- [ ] **B3.1 · M** **Publier l'ISO** en release GitHub avec somme SHA256 et signature
      (clé de `~/.local/share/nashi-signing`).
- [ ] **B3.2 · M** La **CI construit l'ISO** (au moins à chaque version).
- [ ] **B3.3 · M** **Canal `testing`** du dépôt `[nashi]` avant `stable` (un paquet ne
      va aux utilisateurs qu'après un essai).
- [ ] **B3.4 · S** Rythme : **une ISO datée par trimestre** au début.
- [ ] **B3.5 · S** Retirer « There is no download yet » du README quand c'est prêt.

### B4. Visage public

- [ ] **B4.1 [D] · S** **Nom** : vérifier « Nashi OS » (marque, collisions, domaine) et
      réserver le domaine.
- [ ] **B4.2 · M** **Page web** (GitHub Pages au début) : captures, téléchargement,
      installation.
- [ ] **B4.3 · M** **Guide d'installation** et FAQ (UEFI, Secure Boot, clé USB, dépannage).
- [ ] **B4.4 · S** Modèles de signalement de bogue, `CONTRIBUTING.md`, code de conduite.
- [ ] **B4.5 · S** Un endroit pour parler (Discord, forum ou Matrix).
- [ ] **B4.6 [D]** Politique des paquets non libres (firmware, codecs, NVIDIA).

### B5. Multilingue (version réduite pour le palier 1)

Base : `design/nashi-os-multilangues.pdf`, corrigé après la lecture du code.

- [x] **B5.1 [D]** Langue **source** du code : décidé le 2026-12-19, on reste en
      **français**.
- [x] **B5.2 [D]** Décidé le 2026-12-19 : **une seule langue**, celle de l'interface. Airi
      la comprend si elle a un lexique (B5.6) ; sinon elle apprend de l'utilisateur.
- [x] **B5.3 [D]** Décidé le 2026-12-19 : **`.ts` dans git et pull requests**, pas de
      service externe. Fait : guide [docs/TRANSLATING.md](docs/TRANSLATING.md),
      `tools/i18n/check-catalogs.sh` (la CI échoue si un catalogue ne suit pas le code, et
      liste ce qui reste à traduire dans le résumé), tous les catalogues régénérés.
- [x] **B5.4 · M** **Mécanique de langue** (2026-12-19) : la langue de Nashi
      (`kit/language.h`, clé `language` de `NashiDesktop.conf`, vide = celle du système),
      distincte de `LANG`. Nashi Core la porte (`org.nashi.Core.Language`, `SetLanguage`,
      signal `LanguageChanged`) ; `loadTranslations()` l'applique (langue choisie, pays du
      système) puis suit le signal : traductions rechargées et QML retraduit dans chaque
      app, sans code par app ; Airi charge le lexique et la voix de la langue. Réglages ›
      Région › « Langue de Nashi ». `tst_language` sur un bus privé. Reste à essayer dans
      une vraie session.
- [x] **B5.5 · M** **Journal** (2026-12-19) : `who` et `why` sont des identifiants
      (`@airi`, `@asked`…, `Journal::Who`/`Why`) traduits à l'affichage ; chaque ligne garde
      la demande (`kind`, `value`), son texte et sa `language` : dans la même langue le
      texte d'origine, dans une autre la demande redite (`src/core/journaltexts.cpp`,
      ~110 actions ; sinon le texte d'origine). Les anciens fichiers se lisent tels quels.
      Activités nommées par Nashi : `day` + `number`, le nom se refait dans la langue de
      l'écran (le nom reste écrit pour les versions d'avant) ; renommée, elle garde ton nom.
- [x] **B5.6 [T] · L** **Airi, trois niveaux** (2026-12-19) : (1) un **lexique par langue**
      (`apps/airi/intents/lexicon/<code>.json`, actions en clés, phrases en listes ; tout
      fichier ajouté est chargé, sans code). fr et en complets : 158 clés, ≈ 745 phrases ;
      les règles regex n'existant qu'en fr/en y sont passées, sauf ce qui dépend d'une
      forme universelle ou d'une table fr/en (chemins, calculs, numéro de page, couleurs
      d'accent, dossiers, périodes de la mémoire). Clés `action:valeur` pour une valeur
      fixe ; les phrases `talk.crisis` sont cherchées dans toute la phrase ; parmi les
      attrape-tout, le plus précis gagne. `tools/i18n/check-lexicon.py` mesure la
      couverture (lexiques et voix), la CI l'affiche. (2) Les noms viennent du système :
      « ouvre {nom} » retrouve une appli par son nom dans la langue du menu, son nom
      d'origine ou les mots-clés de son `.desktop` (`src/core/appnames.cpp`) ; une page de
      Réglages par son nom traduit, français ou identifiant (`settings.page`, titres et
      mots-clés dans le catalogue du bureau). (3) Airi **apprend** : phrase pas comprise
      → liste d'actions ou même demande redite, retenue dans `learned.json`, vue et oubliée
      dans Réglages › Airi, qui dit aussi quand la langue de Nashi n'a pas de lexique.
      Sa **voix** : un fichier par langue (`voice/<code>.json`, situations et registres,
      anglais pour ce qui manque) plutôt que les `.ts`, car le nombre de variantes change
      d'une langue à l'autre. Testé : `tst_intents`, `tst_airi`, `tst_core`.
      Essai par un locuteur d'une autre langue : avec chaque langue de B5.7.
- [ ] **B5.7 · L** **Langues** du palier 1 : espagnol, allemand, italien, portugais,
      puis japonais, chinois… (14 visées, 5 ou 6 d'abord). Relecture humaine à chaque fois.
- [x] **B5.8 · M** **Polices** (2026-12-19) : `noto-fonts-cjk` dans l'ISO et toujours
      gardé (+189 Mo d'ISO, +300 Mo installé, comme Fedora et Ubuntu : un nom japonais
      s'affiche quelle que soit la langue) ; `ttf-nerd-fonts-symbols-mono` en repli pour les
      invites du terminal ; `noto-fonts-extra` non repris (graisses en plus, pas de langues).
- [x] **B5.9 · M** **Installateur** (2026-12-19) : le live s'ouvre sur l'installateur, dont la
      première page est la langue ; la choisir passe **tout le live** dans cette langue
      (langue de Nashi par Core, B5.4 ; l'anglais si Nashi n'a pas de catalogue).
      L'installé reçoit la langue (`locale.conf`), le clavier (`kxkbrc`, console, X11) et,
      pour le japonais, le chinois et le coréen, **fcitx5** lancé par KWin avec Mozc,
      pinyin, chewing (zh_TW, zh_HK) ou hangul après la disposition du clavier
      (`INPUT_METHOD`, `tst_install`, `tst_install_partitions.sh`). fcitx5 et ses méthodes
      sont dans l'ISO pour tous (≈ 100 Mo installés), activables dans Réglages › Clavier.
      Reste à essayer sur le portable, avec l'ISO reconstruite.
- [x] **B5.10 · M** **Tests** (2026-12-19) : `tests/tst_translations.cpp`, dans ctest donc
      dans la CI. Chaque catalogue garde les `%1` du français, le bon nombre de formes de
      pluriel pour sa langue, aucun texte vide ni trois fois plus long que l'original
      (au-delà du double : signalé) ; l'anglais est complet ; une langue sans catalogue
      retombe sur l'anglais ; les pluriels suivent la règle de chaque langue (0 au
      singulier en français) ; les catalogues sont dans les binaires (hors ligne).
- [x] **B5.12 · M** **Catalogues anglais en retard** (2026-12-19) : les 167 chaînes
      restantes traduites (Réglages, bureau, Atelier, Lecteur) ; B5.10 garde l'anglais complet.
- [x] **B5.11 · S** Retirer « Nashi Pulse » de la liste du PDF (2026-12-19, copie locale
      dans design/, non publiée).

### B6. Fiabilité avant d'ouvrir au public

- [x] **B6.2 · L** **Nashi Spatial phase 4** (2026-12-19) : « mets Terminal en
      hibernation » ferme la fenêtre et garde ce qu'elle montrait (fichiers, dossier,
      page et défilement, place) ; « ramène Terminal », un clic dans « mes surfaces » ou
      « annule » la réveillent telle quelle. Seules les apps Nashi seules dans leur
      processus s'endorment ; les autres : « mets-le de côté ».
      Un terminal où un programme tourne reste ouvert ; une app qui demande
      d'enregistrer et qu'on garde ne dort pas. Ce qui dort appartient à l'activité en
      cours, ne revient pas avec sa reprise, et reste d'une session à l'autre. Testé :
      `tst_activities`, `tst_core`. Reste : l'essayer (G).
- [x] **B6.3 · M** **Page « points de friction KWin / KF6 »** (2026-12-19) :
      [docs/FRICTIONS-KWIN-KF6.md](docs/FRICTIONS-KWIN-KF6.md). Versions essayées
      (KWin 6.8.4, KF 6.33, Qt 6.12.1), API non publiques classées par risque (effet
      C++ `nashi-corners`, `closeWaylandWindows`, `setForeignShortcutKeys`, script
      `nashi-bridge`, écran de verrouillage via `PLASMA_DEFAULT_SHELL`, D-Bus, fichiers
      de config), ce que l'utilisateur verrait, et quoi vérifier après une nouvelle
      version de Plasma.
- [~] **B6.4 [T] · M** Après une mise à jour d'Arch : la CI doit recompiler et publier
      (à vérifier au premier tour réel). Vu le 2026-12-19 : le contrôle programmé
      recompile, teste et publie sans erreur (lancement n° 39), mais il l'a fait alors
      qu'Arch n'avait rien changé (cause inconnue, journal non lu) ; la raison de chaque
      recompilation s'écrit désormais dans le résumé du lancement. GitHub ne tient pas
      l'horaire « toutes les 3 heures » (00h30 et 03h30 UTC sautés) : après une
      nouvelle KWin, les coins peuvent rester carrés quelques heures. Reste : la
      première vraie mise à jour de KWin ou de Qt dans Arch, et le prochain contrôle
      sans changement (attendu : pas de recompilation).

---

## C. Palier 2 : utilisable au quotidien

- [~] **C1 [T] · L** **Centre de logiciels** : fait le 2026-12-20, à essayer (voir G). Le
      Store (`nashi-store`), en Calme : Flathub si l'éditeur y est vérifié, sinon Arch officiel,
      l'AUR signalé (recette lisible, construit avec makepkg) ; les ensembles Jouer,
      Travailler, Créer, Programmer pour les extras ; par la ligne (« installe krita »,
      « retire vlc », « mets mes logiciels à jour ») ; les mises à jour des logiciels aussi
      dans Réglages › Mises à jour.
- [ ] **C2 · M** **Pilotes graphiques** détectés à l'installation (NVIDIA : non géré, B1.5).
- [ ] **C3 · L** **Secure Boot** (shim ou clés propres).
- [ ] **C4 · M** **Retour arrière d'une mise à jour qui casse** (sans instantanés : cache
      de paquets, `downgrade`, avertissement avant une mise à jour risquée).
- [ ] **C5 [T] · M** **Accessibilité** : essai réel avec Orca ; clavier seul partout.
- [ ] **C6 · L** **RTL** (arabe, hébreu) : `LayoutMirroring` dans NashiKit, puis chaque
      écran de Calme. *Aujourd'hui : un seul `layoutDirection` dans tout le code.*
- [ ] **C7 · M** **Paquets de langue** `nashi-lang-<code>` : charger les `.qm` depuis
      `/usr/share/nashi/i18n/` au lieu de les embarquer, anglais embarqué en secours.
- [ ] **C8 · M** **Langues** suivantes (au rythme des relecteurs) ; « langue et région »
      comme surface éphémère de la ligne.
- [ ] **C9 · S** `reflector.timer` : liste de miroirs automatique, configurée avec soin.
- [ ] **C10 · M** **Agenda CalDAV**.
- [ ] **C11 [D] · S** Les **notes dans l'Atelier ?** (Nashi Note reste à part pour l'instant ;
      décider s'il devient le troisième point de départ).
- [ ] **C12 · M** Méthodes de saisie internationales : fcitx5 par défaut, installation
      selon la langue ; vérifier avec XWayland.

## D. Palier 3 : 1.0

- [ ] **D1 · M** Documentation complète (utilisateur, contributeur, architecture à jour).
- [ ] **D2 · M** Politique de sécurité active (`SECURITY.md` existe) et processus de
      correctifs.
- [ ] **D3 · L** Quelques contributeurs ; gouvernance minimale (qui décide, plan de relève).
- [ ] **D4 · M** Versions datées régulières, notes de version publiques.
- [~] **D5 [T] · M** Mesurer la mémoire et le démarrage du bureau complet : fait sur le
      PC principal, avant et après les corrections ([MESURES.md](docs/MESURES.md)). Reste à
      lancer `tools/measure/measure.sh` sur le portable, sur batterie.
- [ ] **D6 [T] · M** Essai sur une troisième machine, puis d'autres (voir B2).

---

## E. La vision (après le palier 1)

### E1. Surfaces et apps

- [ ] **E1.1 · M** **Dissoudre les apps, étape 1** : retirer Lieux, le Lecteur et l'Atelier
      du lanceur ; ils n'existent que par la ligne (« montre mes documents », « ouvre
      thèse »), les activités et les fichiers récents. Vérifier d'abord ce que la ligne
      sait déjà dire pour les dossiers.
- [ ] **E1.2 · M** **Étape 2** : verbes de Lieux déclarés à Core (« nouveau dossier »,
      « renomme… », « déplace ça dans… », « copie ça dans… », « mets à la corbeille »,
      « montre les récents », « trie par date »).
- [ ] **E1.3 · L** **Étape 3** : verbes du Lecteur (PDF : « va à la page 12 », « cherche… » ;
      film : « pause », « sous-titres » ; image : « fais pivoter », « exporte en… »).
      Une surface à la fois.

### E2. Airi

Airi phases 1 à 3 (fondations natives, intelligence native, intégration système) sont faites.

- [ ] **E2.1 · L** **Voix locale** (phase 4) : reconnaissance, synthèse, micro, activation
      facultative.
- [ ] **E2.2 · M** **Validation** (phase 5) : T01 à T09 du PDF `airi-native.pdf` (intentions,
      commandes système, multilingue, ambiguës, sécurité, RAM/CPU, anciennes données,
      installation réelle, sans Internet ni GGUF).
- [ ] **E2.3 · L** **`llama.cpp` facultatif** (phase 6) : gestionnaire de modèles GGUF,
      chargement à la demande. Airi reste sobre : jamais bavarde, jamais obligatoire.
- [ ] **E2.4 · L** **Comprendre au lieu de reconnaître** : un petit modèle local traduit une
      phrase libre vers les capacités de Core, les règles (163 FR, 153 EN) en secours.
- [ ] **E2.5 · M** **Proposer au bon moment**, discrètement (« ce PDF va avec l'activité
      Thèse »). Le plus difficile est de ne pas devenir agaçant.
- [ ] **E2.6 [T] · M** Reprise de ses vraies données, démarrage à la demande, page Airi de
      Réglages, relire ses phrases à l'usage.

### E3. Plus tard

- [ ] **E3.1 · L** La voix partout, puis la **continuité entre appareils**. De loin le plus gros.

---

## F. Ménage et dette technique

- [x] **F1 · M** **Découper les gros fichiers** (2026-12-23) : douze fichiers, dont Lieux,
      l'installateur, la ligne d'Airi, le Store et le terminal. Le détail est dans
      `docs/ANALYSE-2026-12-22.md`, § 5.10.
- [ ] **F2 · M** Settings est monolithique (13 800 lignes) : l'organiser en modules.
- [ ] **F3 · S** `design/` : trier les maquettes (garder `calme`, ranger les anciennes
      générations : Flow v1.3, Vision 4, Réglages Orbite, `orbite/`, `calme-horizon/`).
      Local seulement, jamais publié.
- [ ] **F4 · S** `tools/test/` : documenter ou retirer `check-session.sh` et `install-arch.sh`.
- [ ] **F5 · S** `session/README.md` : vérifier les mots « lanceur » et la clé `launcher`
      (vocabulaire KDE, pas l'ancien lanceur d'apps).
- [ ] **F6 · S** `DEPENDANCES.md` : revérifier les versions (Plasma, KDE Frameworks).
- [ ] **F7 · S** Docs : garder la convention des langues (anglais pour README,
      ARCHITECTURE, CHANGELOG, SECURITY ; français pour le travail du mainteneur).
- [ ] **F8 · S** Supprimer `build/` périmé de temps en temps (≈ 940 Mo).
- [ ] **F9 · M** Core tourne dans `nashi-desktop` : si le shell tombe, Core aussi. Voir si
      un processus à part vaut le coût.
- [ ] **F10 · S** Phases d'Airi : elles sont dans `design/airi-native.pdf` ; en citer le
      résumé dans ARCHITECTURE.md.

---

## G. Essais [T] à faire sur la machine

- [ ] **[T]** « cherche rapport dans downloads », « trouve les pdf dans ~/Documents »
      (les chemins seuls sont validés le 19 déc.). Idée : compléter le chemin à la frappe.

Un essai réussi : retirer la ligne. Un essai raté reste ici avec ce qui a été observé.

### La ligne par Core (2026-12-23)
- [ ] **[T]** Depuis la ligne, avec le début du mot : hiberner, se déconnecter (deux
      « Entrée »), thème, Bluetooth, lumière nuit. Le geste se fait, et
      « qu'as-tu fait ? » le montre.

### Installer, lire le japonais (2026-12-24)
- [ ] **[T]** `yay` puis la ligne : l'application est trouvée sans se déconnecter (2 à 3 s),
      et disparaît une fois retirée.
- [ ] **[T]** Sur le portable, après la mise à jour : Discord en japonais, sans carrés, avec
      les formes japonaises des kanji.
- [ ] **[T]** Store : « vérifié » et « non vérifié » se voient sur les logiciels de Flathub ;
      « installe » sur un logiciel de l'AUR montre l'avertissement avant de construire.
- [ ] **[T]** Store : « installe » sur Discord ouvre le choix entre Flathub et Arch officiel.
- [ ] **M** Réglages › Région ne propose que les langues déjà générées : pouvoir en ajouter
      une (`locale-gen`), par exemple le japonais sur un système installé en français.

### Le Store (C1)
- [ ] **[T]** Installer puis retirer depuis la surface : un logiciel de Flathub (Krita),
      un d'Arch (Steam, mot de passe demandé), un de l'AUR (« lis la recette », puis
      construit et installé) ; « ouvre » les lance.
- [ ] **[T]** Par la ligne : « installe firefox », « installe un navigateur » (« Lequel ? »),
      « installe ventoy » (variantes, puis l'avertissement de l'AUR), « installe de quoi
      jouer », « retire vlc » puis « annule », « mets mes logiciels à jour » ; la
      notification de fin quand la fenêtre n'est pas devant. Le bureau reste fluide pendant
      que la ligne dit « Je cherche… », même Store fermé ou réseau coupé.
- [ ] **[T]** Mettre à jour un logiciel de l'AUR : « recette à lire » la première fois, la
      fiche montre la recette (ou ce qui change), « j'ai lu, mets à jour » la construit ;
      la fois suivante, seulement ce qui a changé.
- [ ] **[T]** Réglages › Mises à jour : la liste des logiciels à mettre à jour, « Mettre à
      jour », « Ouvrir le Store » ; un premier démarrage sur une installation neuve (le
      catalogue de Flathub se télécharge).

### Calme et l'Atelier
- [ ] **[T]** L'Atelier (`nashi-workshop`) : « nouvelle page » et « nouveau tableau » l'ouvrent ;
      un `.odt` ou un `.ods` ouvert depuis Lieux ou le Lecteur y arrive ; rien d'écrit avant
      qu'on tape.
- [ ] **[T]** Tableau : « nouveau tableau », saisie, tri, fichier rouvert depuis Lieux, puis
      dans LibreOffice.
- [ ] **[T]** Tableau depuis la ligne : « trie par rareté », « combien de rares », « filtre
      légendaires », « ajoute une colonne prix », « exporte ça en excel », « annule ».
- [ ] **[T]** La page (`.odt`) : « nouvelle page », titre, gras, liste, export Word et PDF ;
      rouvrir un `.odt` fait dans LibreOffice.
- [ ] **[T]** Interfaces des applications : les parcourir une à une dans la vraie session.

### Dans la session
- [ ] **[T]** Core, étape 4 : Spatial par Core (« active/désactive Spatial », « montre mes
      surfaces », « réduis X », « agrandis X », « verrouille la disposition », « ouvre downloads
      dans le terminal »), tout se défait par « annule ».
- [ ] **[T]** Core, étape 5 : enchaîner plusieurs actions (« ferme tout et garde Netflix »,
      « ferme Discord et arrête ses processus », « ouvre Netflix et mets le focus dessus »,
      « ferme Steam et Discord ») ; une étape qui échoue arrête la suite.
- [ ] **[T]** Interface éphémère déclarée par une app : « lecture » pendant un film, « page »
      dans un PDF.
- [ ] **[T]** Mémoire : Réglages › Mémoire, puis « qu'est-ce que je faisais hier » après avoir
      ouvert un fichier dans une autre app.
- [ ] **[T]** Activités sans Spatial : chaque fenêtre retrouve sa place.
- [ ] **[T]** Hibernation (B6.2) : « mets Terminal en hibernation », « mes surfaces »,
      « ramène Terminal » ; l'Atelier avec un texte non enregistré ;
      ranger puis reprendre l'activité ; fermer la session et revenir.
- [ ] **[T]** Réglages : modifier un raccourci, changer de méthode de saisie.
- [ ] **[T]** Extinction avec des applications ouvertes, XWayland compris.
- [ ] **[T]** Mosaïque à la souris.
- [ ] **[T]** Partage d'écran dans OBS (Discord fonctionne).
- [ ] **[T]** XWayland avec fcitx5 ; sélecteur de fichiers d'un Flatpak.
- [ ] **[T]** Coins arrondis des apps tierces après une vraie mise à jour de KWin.

### Installation (voir A et B1)
- [ ] **[T]** Installation `minimal`, sans `plasma-workspace` (B1.3).

---

## Direction (rappel)

- **Calme** : un bureau minimaliste. Une ligne d'intention, des activités, de la mémoire,
  des objets et des verbes, des contrôles éphémères.
- **Nashi Core** : le moteur d'actions. La ligne et Airi passent par lui.
- **Nashi Spatial** : les fenêtres deviennent des surfaces que le bureau dispose seul
  (Focus, Coexistence, Dormant, puis Hibernation). Toujours un mode traditionnel.
- **Airi** : l'IA compagnon de Nashi, voix et présence. Aucune IA distante obligatoire.
- **Surfaces** : Lieux retrouve, le Lecteur consulte, l'Atelier crée. On y arrive par la
  ligne, pas par une icône.

## Décisions prises

- **Composants conservés** : KWin, KDE Frameworks, KScreenLocker, PowerDevil, libkscreen et
  l'agent polkit. Les réécrire coûterait très cher. Voir [DEPENDANCES.md](DEPENDANCES.md).
- **Configuration partagée avec Plasma** (énergie, écrans, verrouillage) : assumée.
- **Nashi DE reste installable sur une Arch ordinaire**, Nashi OS vient par-dessus.
- **Surfaces, pas apps** (2026-12-15) : Lieux, le Lecteur et l'Atelier ne fusionnent pas.
- **Airi est la mascotte et l'IA de Nashi** ; Core est son moteur d'actions.
- **ext4 simple, pas d'instantanés** (2026-12-18).
- **UEFI seulement** pour l'installateur (message clair en BIOS), à revoir en B1.4.
- **zram, pas de swap disque** (2026-12-19), `vm.swappiness=180`.
- **Les extras (jeux, bureautique, développement) ne sont pas dans l'ISO** : ils iront dans
  le centre de logiciels (C1).
- **Les phases 1 à 3 d'Airi sont faites** (fondations natives, intelligence native,
  intégration système).
