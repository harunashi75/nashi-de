# Feuille de route Nashi OS

Au 2026-12-24 : ce qui reste **à construire et à essayer**, rien d'autre. Ce qui
existe mais marche mal est dans [AMELIORATIONS.md](AMELIORATIONS.md), ce qui est fait
dans le [CHANGELOG](CHANGELOG.md).

**Objectif** : que Nashi OS devienne une vraie distribution, que des inconnus
installent et utilisent (modèles : EndeavourOS, Garuda, CachyOS). Une première
version publique est prête quand quelqu'un d'autre l'installe sans aide. Nashi DE
reste installable sur une Arch ordinaire.

Chaque point a un numéro, qu'on cite dans les commits (« R12 »). Un point fini est
retiré ; les numéros ne sont pas réutilisés. **S** : une séance, **M** : quelques
séances, **L** : un gros chantier. **[T]** : à valider sur la vraie machine ; un essai
raté reste ici, avec ce qui a été observé. **[D]** : décision à prendre avant de coder.

## Installation

- **R1 [T] · M** Disque chiffré (LUKS) : la phrase est demandée au démarrage, y compris
  avec un clavier à variante ou `gb`, que la console ne connaît pas.
- **R2 [T] · M** Double démarrage avec un vrai Windows, ou un autre Linux.
- **R3 [T] · S** Nashi DE sans `plasma-workspace`, sur une Arch ordinaire : luminosité,
  veille, énergie (`tools/test/install-arch.sh minimal`, puis `check-session.sh`).
- **R4 [T] · S** Garder un `/home` existant (partitionnement manuel).
- **R70 [T] · M** L'installateur refait, sur une ISO reconstruite : essayer puis revenir par
  « installer », le Wi-Fi et son réseau gardé, le manuel (disque vide, puis à côté d'un
  autre système), la mise à jour pendant l'installation, et sans Internet.
- **R5 [T] · S** Installateur dans une autre langue, avec une ISO reconstruite ; japonais,
  chinois ou coréen avec fcitx5.
- **R67 [T] · S** L'entrée « Nashi OS (secours) » démarre, sur une installation neuve.
- **R68 [T]** Le ciel, la météo et le fond : choisir sa ville, passer une journée en auto (lever,
  coucher), pluie ou neige réelles, revenir de veille, l’aura et une image à soi.
- **R6 · L** Redimensionner une partition depuis l'installateur.
- **R7 · S** Double démarrage : accorder l'horloge de Windows (heure locale) et celle de
  Linux (UTC).
- **R8 · M** Détecter la carte graphique et choisir ses pilotes (NVIDIA non géré).
- **R9 · L** Secure Boot (shim ou clés propres).

## Matériel

- **R10 [T] · S** Sur le système installé : son, vidéo, Bluetooth, Wi-Fi, impression,
  `fwupdmgr get-devices`, `powerprofilesctl`.
- **R11 [T] · S** Pare-feu : il ne gêne ni Torrent, ni le partage SMB/SFTP de Lieux, ni
  Discord, ni Steam.
- **R12 [T] · S** Écran HiDPI, deux écrans, veille et réveil.
- **R13 [T] · S** Batterie du portable : `tools/measure/measure.sh`, secteur débranché.
- **R14 [T] · L** Cinq machines au moins (Intel, AMD, NVIDIA, portable, tour), et un
  tableau « matériel testé » dans le README.

## Distribution

- **R15 · M** Publier l'ISO sur GitHub, avec somme SHA256 et signature, puis retirer
  « There is no download yet » du README.
- **R16 · M** La CI construit l'ISO à chaque version.
- **R17 · M** Canal `testing` du dépôt `[nashi]` avant `stable`.
- **R18 · S** Versions et ISO datées, une par trimestre au début, avec des notes de version.
- **R19 [T] · S** Première vraie mise à jour de KWin ou de Qt par la CI, jusqu'aux coins
  arrondis sur la machine.
- **R20 · M** Revenir en arrière après une mise à jour qui casse, sans instantanés.
- **R21 · S** `reflector.timer` : liste de miroirs automatique, réglée avec soin.

## Visage public

- **R22 [D] · S** Nom « Nashi OS » : marque, collisions ; réserver le domaine.
- **R23 · M** Page web : captures, téléchargement, installation.
- **R24 · M** Guide d'installation et FAQ (UEFI, Secure Boot, clé USB, dépannage).
- **R25 · M** Documentation complète : utilisateur et contributeur.
- **R26 · S** Modèles de signalement, `CONTRIBUTING.md`, code de conduite.
- **R27 · S** Un endroit pour parler (Discord, forum ou Matrix).
- **R28 [D] · S** Politique des paquets non libres (firmware, codecs).
- **R29 · M** Suivi des failles et des correctifs, en plus de `SECURITY.md`.
- **R30 · L** Quelques contributeurs, et une règle simple : qui décide, qui prend la relève.

## Langues

- **R31 · L** Cinq ou six langues relues par un humain, Airi comprise : espagnol,
  allemand, italien, portugais, puis japonais, chinois…
- **R32 [T] · S** Changer la langue de Nashi dans une vraie session.
- **R33 · M** Réglages › Région : ajouter une langue du système qui n'est pas encore
  générée (`locale-gen`).
- **R34 · M** « Langue et région » depuis la ligne.
- **R35 · M** Paquets de langue séparés (`nashi-lang-<code>`).
- **R36 · L** Écriture de droite à gauche (arabe, hébreu).
- **R37 [T] · M** Méthodes de saisie : en changer dans Réglages, fcitx5 avec une
  application XWayland.
- **R38 [T] · S** Portable : Discord en japonais, sans carrés, avec les formes japonaises.

## Bureau et applications

- **R39 · M** Changer d'utilisateur : greetd n'ouvre pas de seconde session.
- **R40 [D] · L** Dissoudre Lieux, le Lecteur et l'Atelier dans la ligne : les retirer de
  la liste des applications, puis donner leurs verbes à Core (« nouveau dossier »,
  « va à la page 12 »…). À trancher : cela cache davantage, à l'inverse de la 0.4.0.
- **R41 · M** Agenda CalDAV.
- **R42 [D] · S** Les notes dans l'Atelier, ou à part.
- **R43 [T] · M** Accessibilité avec Orca, et tout au clavier.

## Airi

- **R44 · L** Voix locale : reconnaissance, synthèse, micro, activation facultative.
- **R45 · L** Comprendre une phrase libre avec un petit modèle local facultatif
  (`llama.cpp`), les règles en secours.
- **R46 · M** Proposer au bon moment, sans devenir agaçante.
- **R47 [T] · M** Validation T01 à T09 (phase 5, voir [ARCHITECTURE.md](ARCHITECTURE.md)), reprise de ses données, page Airi de
  Réglages, ses phrases à l'usage.
- **R48 · L** La voix partout, puis la continuité entre appareils.

## Essais dans la session

- **R49 [T]** Store, par la surface : installer, ouvrir et retirer un logiciel de Flathub,
  un d'Arch, un de l'AUR ; « vérifié » et « non vérifié » ; l'avertissement de l'AUR ; le
  choix de la source pour Discord.
- **R50 [T]** Store, par la ligne : « installe firefox », « installe un navigateur »,
  « installe ventoy », « installe de quoi jouer », « retire vlc » puis « annule ». Le
  bureau reste fluide, même réseau coupé.
- **R51 [T]** Store, mises à jour : la recette de l'AUR à lire quand elle change ;
  Réglages › Mises à jour ; premier démarrage sur une installation neuve.
- **R52 [T]** Un logiciel installé avec `yay` apparaît dans la ligne en 2 à 3 s, et
  disparaît une fois retiré.
- **R53 [T]** La ligne : hiberner, se déconnecter, thème, Bluetooth, veilleuse ; « qu'as-tu
  fait ? » les montre.
- **R54 [T]** « cherche rapport dans downloads », « trouve les pdf dans ~/Documents ».
- **R55 [T]** Atelier : « nouvelle page », « nouveau tableau », ouverture depuis Lieux et le
  Lecteur, aller-retour avec LibreOffice, export Word et PDF.
- **R56 [T]** Tableau depuis la ligne : « trie par rareté », « combien de rares »,
  « ajoute une colonne prix », « exporte ça en excel », « annule ».
- **R57 [T]** Spatial par la ligne : « réduis X », « agrandis X », « verrouille la
  disposition », puis « annule » ; mosaïque à la souris ; activités sans Spatial.
- **R69 [T]** Le trait en haut de la fenêtre active : il s'ouvre en mots à la souris ;
  focus et mosaïque, réduire, fermer ; sur une application tierce, en thème clair aussi.
- **R58 [T]** Plusieurs actions à la suite : « ferme tout et garde Netflix », « ferme Steam
  et Discord » ; une étape qui échoue arrête la suite.
- **R59 [T]** Hibernation : « mets Terminal en hibernation », « ramène Terminal », un texte
  non enregistré, fermer la session et revenir.
- **R60 [T]** « lecture » pendant un film, « page » dans un PDF.
- **R61 [T]** Mémoire : « qu'est-ce que je faisais hier ».
- **R62 [T]** Modifier un raccourci dans Réglages.
- **R63 [T]** Éteindre avec des applications ouvertes, XWayland compris.
- **R64 [T]** Partage d'écran dans OBS ; sélecteur de fichiers d'un Flatpak.
- **R65 [T]** Parcourir l'interface de chaque application.

## Idée à garder

- **R66 · S** La ligne complète un chemin pendant la frappe.

---

## Décisions prises

Ce ne sont pas des tâches, mais ce que les points ci-dessus doivent respecter.

- **Calme reste sobre** : les boutons restent des mots, et les actions au survol sont
  voulues, comme sous Hyprland. Pas de retour aux boutons de fenêtre toujours visibles.
- **Une phrase n'est jamais exécutée comme une commande** ; la ligne et Airi passent par Core.
- **Aucune IA distante obligatoire.** Airi est la mascotte et l'IA de Nashi.
- **Core reste dans le bureau**, pas dans un processus à part : la ligne l'interroge à
  chaque frappe, et ses capacités se servent des objets du bureau. Après une panne, le
  bureau revient en une demi-seconde environ, sans fermer les fenêtres. À revoir si de
  vraies pannes apparaissent.
- **Lieux, le Lecteur et l'Atelier ne fusionnent pas** : retrouver, consulter, créer.
- **Composants KDE conservés** : KWin, KDE Frameworks, KScreenLocker, PowerDevil,
  libkscreen, l'agent polkit ([DEPENDANCES.md](DEPENDANCES.md)). Leur configuration est
  partagée avec Plasma.
- **ext4, sans instantanés** ; zram sans swap disque (`vm.swappiness=180`).
- **UEFI seulement** ; en BIOS, l'installateur le dit et s'arrête.
- **NVIDIA non géré**, comme sur Arch : le pilote libre par défaut.
- **Les extras** (jeux, bureautique, développement) sont dans le Store, pas dans l'ISO.
- **Français** pour les textes du code ; **une seule langue** pour l'interface et Airi ;
  traductions dans git ([TRANSLATING.md](docs/TRANSLATING.md)).
- **Documents** : anglais pour README, ARCHITECTURE, CHANGELOG et SECURITY, français pour
  le travail du mainteneur.
