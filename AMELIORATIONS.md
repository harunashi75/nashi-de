# Ce qui reste à faire

Mis à jour le 2026-12-16. Tout ce qui était fait et validé a été retiré : il
reste dans l'historique Git (`git log -- AMELIORATIONS.md`). Les essais **[T]**
sont dans [ROADMAP.md](ROADMAP.md). Une ligne réglée et vérifiée est retirée
d'ici, avec sa date dans le [CHANGELOG](CHANGELOG.md).

Ordre conseillé : d'abord ce qui rend l'existant fiable, ensuite ce qui fait
vivre la vision, en dernier ce qui ajoute des couches.

## 1. Fiabilité

- [ ] **Nashi Spatial, phase 4 : hibernation et restauration des activités.**
      Le plus gros morceau ; Spatial perd de son intérêt sans elle.
- [x] **Coins arrondis pour les applications tierces** : un effet KWin en C++
      (`kwin/effects/nashi-corners`, activé par la session). Il donne le rayon
      des fenêtres Nashi (10 px) aux fenêtres sans décoration, pas en plein
      écran ni agrandies ; KWin 6.8 fait le découpage. Vérifié dans un KWin
      imbriqué (coins ronds avec, carrés sans et une fois agrandie). À
      recompiler après chaque mise à jour de KWin : la CI le fait (ci-dessous).
- [x] **Après une mise à jour d'Arch** (Qt, KDE) : la CI compare toutes les
      3 heures les versions d'Arch (`packaging/built-against.sh` : KWin exact,
      Qt mineur, libtorrent, libvterm) à celles du dépôt `[nashi]` publié
      (`built-against.txt`), et recompile et republie seulement si l'une a
      changé ou si `main` n'est pas publié. À vérifier au premier tour.
- [ ] **Gros fichiers à découper** : `apps/places/qml/Main.qml` (plus de 1 500
      lignes), puis `systemcapabilities.cpp` et `AskBar.qml`.
- [ ] **Points de friction KWin / KF6** : écrire une page (versions testées,
      API non publiques utilisées, ce qui casserait). La dépendance est le
      risque structurel du projet.

## 2. Installation et système

- [ ] **Installateur : double démarrage.**
- [ ] **Installation `minimal`**, sans `plasma-workspace` : voir ce qu'il reste
      à faire avant de l'essayer.
- [ ] **« Changer d'utilisateur »** : greetd ne sait pas ouvrir une seconde
      session, à revoir avec Nashi Login Manager.

## 3. Calme : la ligne, Core, les activités

- [x] **Interface éphémère** : une app déclare ses propres contrôles par D-Bus
      (le Lecteur d'abord, avec la position de lecture). Fait : `AppControls`
      (kit) et `AppControlsClient` ; à essayer sur la machine : « lecture »
      pendant un film, « page » dans un PDF.
- [x] **Mémoire** : une page dans Réglages (pause, durée, tout oublier) ; les
      fichiers ouverts par les apps tierces (`recently-used.xbel`). Fait ; à
      essayer dans la vraie session (Réglages › Mémoire, puis « qu'est-ce que
      je faisais hier » après avoir ouvert un fichier dans une autre app).
- [x] **Activités** : remettre les fenêtres à leur place. Fait : chaque
      fenêtre garde sa position, sa taille, agrandie ou réduite ; à la reprise,
      elle la retrouve en arrivant. Avec Nashi Spatial (par défaut), seul
      « réduite » est rendu : Spatial dispose lui-même le reste. À essayer
      sans Spatial dans la vraie session.
- [x] **Reprendre une activité** : fichiers de l'Éditeur, dossier de Lieux, page
      web redescendue. Déjà fait le 2026-12-14 : f606394 (les apps écrivent ce
      qu'elles montrent, `kit/openfiles.h`) et ec580b8 (la page web redescend) ;
      la page d'un PDF, l'instant d'un film et le curseur d'un texte reviennent
      avec le fichier (`kit/positions.h`). Testé dans `tst_activities` et
      `tst_openstate`.
- [x] **La ligne** : « ouvre le dossier … », « lance … via steam » et « met sur
      pause/play » marchent (a06d998, testés dans `tst_intents`). La pause marche
      aussi sur une page de Nashi Web : Qt WebEngine publie lui-même la lecture
      en MPRIS (`org.mpris.MediaPlayer2.chromium.instance<pid>`), vérifié le
      2026-12-18 avec une page audio et `Pause` par D-Bus. (Une note précédente
      disait le contraire : l'essai était faux, la page ne s'était pas ouverte.)
- [ ] **Dissoudre les apps** : chacune déclare ses verbes et ses contrôles à
      Core. Lieux, le Lecteur et l'Atelier deviennent des *surfaces* qu'on
      atteint par la ligne, sans fusion.
      - [ ] Étape 1 : retirer Lieux, le Lecteur et l'Atelier du lanceur ; ils
            n'existent que par la ligne (« montre mes documents », « ouvre
            thèse »), les activités et les fichiers récents. On retrouve ses
            fichiers par le nom, par les récents, par l'activité, par les
            suggestions de la ligne vide, et « montre mes dossiers » ouvre
            Lieux à la racine. À vérifier d'abord : ce que la ligne sait déjà
            dire pour les dossiers (« ouvre mes téléchargements », « trouve
            mes PDF »).
      - [ ] Étape 2 : verbes de Lieux déclarés à Core : « nouveau dossier »,
            « renomme… », « déplace ça dans… », « copie ça dans… », « mets à
            la corbeille », « montre les récents », « trie par date ».
      - [ ] Étape 3 : verbes du Lecteur hors tableau et page : PDF (« va à la
            page 12 », « cherche… »), film (« pause », « sous-titres »), image
            (« fais pivoter », « exporte en… »). Une surface à la fois.

## 4. Apps

- [ ] **Agenda** : CalDAV.
- [ ] **Les notes dans l'Atelier ?** Nashi Note reste à part pour l'instant ;
      à décider s'il devient le troisième point de départ (« note »).

## 5. Airi

Airi est l'IA compagnon de Nashi, créée avant lui (`airi_mini`) et intégrée au
bureau. Elle est la voix et la présence, avec un visage plutôt qu'une simple
fenêtre de discussion (choix pris avec Vision 4 et le bureau en orbite). Core
est le moteur qui exécute les actions.

- [x] **Doc** : expliquer qu'Airi est l'IA de Nashi et Core son moteur
      d'actions, pour qu'un lecteur extérieur ne se demande pas « à quoi sert
      Airi ». Fait dans le README et ARCHITECTURE.md (Airi = qui comprend, sans
      modèle de langage ; Core = qui agit).
- [ ] **Voix locale** (phase 4).
- [ ] **Validation** (phase 5).
- [ ] **`llama.cpp` en extension facultative** (phase 6). Garder Airi sobre :
      jamais bavarde, jamais obligatoire.
- [ ] **Comprendre au lieu de reconnaître** : aujourd'hui des règles écrites
      (163 en français, 153 en anglais). Un petit modèle local traduit une
      phrase libre vers les capacités de Core, les règles en secours
      (« il fait trop clair » baisse la luminosité). Plus utile quand Core
      connaîtra plus d'actions.
- [ ] **Proposer au bon moment**, discrètement (« ce PDF va avec l'activité
      Thèse »). Le plus difficile est de ne pas devenir agaçant.

## 6. Plus tard

- [ ] **La voix**, puis la continuité entre appareils. De loin le plus gros.

## Essais restants

Hors de cette liste de construction, mais à ne pas perdre : le tableau depuis
la ligne (« trie par rareté », « exporte ça en excel », « annule »), la page
`.odt` (Entrée en fin de titre, puce vide, `Ctrl+B` / `Ctrl+I`, rouvrir un
`.odt` fait dans LibreOffice), mesurer la mémoire et le démarrage, Orca, une
troisième machine, tester les interfaces des applications. Le détail est dans
[ROADMAP.md](ROADMAP.md).
