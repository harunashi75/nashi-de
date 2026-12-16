# Ce qui est à améliorer

Relevé le 2026-12-14 (code, doc, captures du README et tests), hors des essais
**[T]** de [ROADMAP.md](ROADMAP.md). On avance une étape à la fois ; une ligne
réglée et vérifiée est cochée avec sa date.

## Étape 1 — Petites corrections

- [x] (2026-12-14) **Contraste du texte pâle.** `faint` (`ui/Calme.qml`) donne 2,2:1 en
      sombre et 1,8:1 en clair. Il sert aussi à des actions (« défaire » dans
      le journal). Viser 4,5:1 pour ce qui se lit ou se clique, et garder la
      teinte très pâle pour les traits et le décor. Vérifier aussi les teintes
      équivalentes du kit.
- [x] (2026-12-14) **`activities.json` sans `0600`.** Il contient des chemins et des pages.
      L'aligner sur la mémoire et le journal (`src/core/activities.cpp`,
      écriture du fichier).
- [x] (2026-12-14) **« menu » qui flotte dans l'en-tête** quand Spatial est désactivé : les
      mots cachés (réduire, agrandir, fermer) gardent leur place
      (`kit/NWindow.qml`, `extraRow`).

## Étape 2 — Finitions visuelles

- [x] (2026-12-14) **Réponse de la ligne** : boîte plus lourde que le reste, étiquette
      « Demande » presque illisible (`ui/AskBar.qml`).
- [x] (2026-12-14) **Titres en double** : « Réglages » dans l'en-tête et en grand titre,
      « Documents — Lieux » et « Lieux › Documents », de même dans l'Agenda.
- [x] (2026-12-14) **Langues de l'installateur** : longue liste avec des codes bruts
      (`bhb_IN`). Mettre en tête les langues traduites (français, anglais) et
      écarter les entrées sans nom lisible (`apps/install/installlogic.cpp`).
- [x] (2026-12-14) **Captures du README**, à refaire après les finitions ci-dessus.

## Étape 3 — Usage au quotidien

- [x] (2026-12-14) **Découvrir la ligne** : au repos, rien ne dit ce qu'on peut demander.
      Une suggestion pâle et changeante dans la ligne vide.
- [x] (2026-12-14) **Vignettes dans Lieux**, au moins pour les images. Le code existe encore
      (`apps/places/filethumbnail.cpp`), les lignes ne l'affichent plus.
- [x] (2026-12-14) **Agenda** : importer un `.ics`.
- [ ] **Agenda** : CalDAV, ensuite.

## Étape 4 — Fond technique

- [x] (2026-12-14) **Dire ce que valent les permissions** : elles encadrent les demandes à
      Nashi Core, mais un programme de la session peut agir sans lui. L'écrire
      dans la doc et dans Réglages › Permissions.
- [x] (2026-12-14) **Sortir la logique du QML** dans les gros fichiers : Lieux, Éditeur,
      la ligne.
- [x] (2026-12-14) **Une seule palette** pour le shell (`ui/Calme.qml`) et le kit.
      Les couleurs vivent dans `kit/Theme.qml` ; Calme n'en garde que les noms courts.
      Restent à part : l'écran de connexion et l'écran verrouillé (toujours sombres, mode
      contraste) et le Terminal (C++).

## Étape 5 — Gros chantiers, à décider un par un

- [ ] **Installateur** : double démarrage.
- [ ] **Retour en arrière** après une mauvaise mise à jour (instantanés).

## Étape 6 — Ménage et documentation

Relevé le 2026-12-14 lors du compte-rendu du projet.

- [x] (2026-12-14) **Supprimer `airi-native/`** : la migration est finie et tout
      existe dans `~/Downloads/airi_mini` (à ne pas toucher). Les anciennes
      conversations s'importent dans Airi depuis `airi_mini/data`.
- [x] (2026-12-14) **README** : il annonce encore l'essai de l'ISO, déjà fait, et ne dit rien
      de « reprendre exactement » ni des nouvelles phrases.
- [x] (2026-12-14) **CHANGELOG** : ajouter les changements du 2026-12-14.
- [x] (2026-12-14) **ROADMAP** : trier les lignes « à essayer » **[T]** : retirer ce qui sert
      déjà au quotidien, garder ce qui n'a vraiment pas été essayé.
- [x] (2026-12-14) **Retirer `old/`** (l'ancien bureau, non compilé) : l'historique Git le
      garde. Mettre à jour le README et la ROADMAP qui le citent.
- [x] (2026-12-14) **Version 0.3.0**.

## Étape 7 — Essais en vrai des nouveautés

- [ ] **La ligne** : « met sur pause/play » sur YouTube, « ouvre le dossier … »,
      « lance … via steam ».
- [ ] **Reprendre une activité** : fichiers de l'Éditeur, dossier de Lieux, page
      web redescendue.
- [ ] **Rouvrir** : un PDF à sa page, une vidéo à sa position, un texte à sa
      sélection.
- [ ] **Étapes 2 et 3** : exemples pâles de la ligne, vignettes dans Lieux,
      import d'un `.ics`.

## Étape 8 — Solidité

- [ ] **Gros fichiers** à découper : `apps/places/qml/Main.qml` (plus de 1 500
      lignes), puis `systemcapabilities.cpp`, `AskBar.qml`.
- [ ] **Tester les interfaces** des applications : les tests portent surtout sur
      la logique.
- [ ] **Après une mise à jour d'Arch** (Qt, KDE) : voir si Nashi doit être
      recompilé, et recompiler le dépôt `[nashi]` sans attendre un envoi.
- [ ] **Mesurer** la mémoire et le temps de démarrage du bureau.
- [ ] **Accessibilité** : essai réel avec le lecteur d'écran Orca.
- [ ] **Autre matériel** : essayer Nashi sur une troisième machine.

## L'Atelier : la page et le tableau — à reprendre ici

Une page et un tableau simples, pas une suite bureautique, enregistrés aux
formats libres de LibreOffice. Maquette approuvée le 2026-12-14 :
`design/calme/atelier.html` (locale).

**Trois surfaces, trois intentions (décidé le 2026-12-15)** : Lieux *retrouve*,
le Lecteur *consulte*, l'Atelier *crée*. On les présente comme des surfaces,
pas des apps : on y arrive par la ligne, pas par une icône. Le but est que
aucune des trois n'en fasse trop. Word, Excel et « Office » ne servent pas de
modèle ; leurs formats restent un export.

- [x] (2026-12-15) **L'Atelier sort du Lecteur** : la page et le tableau
      passent dans `apps/atelier` (`nashi-atelier`), tels quels. « nouvelle
      page » et « nouveau tableau » l'ouvrent ; les `.odt` et `.ods` s'y
      ouvrent ; le Lecteur les lui passe s'il en reçoit un. Le coin pâle et
      les verbes sont maintenant dans le kit (`NCorner`, `NVerbs`).
      À essayer : « nouvelle page », « nouveau tableau », ouvrir un `.ods`
      depuis Lieux, « trie par… » sur un tableau ouvert, et reprendre une
      activité qui avait une page ouverte.
- [ ] **Les notes dans l'Atelier ?** Nashi Note reste à part pour l'instant ;
      à décider s'il devient le troisième point de départ (« note »).

- [x] (2026-12-14) **Le tableau (`.ods`)** : « nouveau tableau »,
      saisie, tri, renommer et supprimer une colonne. Essayé dans la session :
      « ça fonctionne super bien ».
- [x] (2026-12-14) **Lieux ouvre les documents** au lieu d'entrer dedans comme
      dans une archive (`.ods`, `.odt`, `.docx`, `.xlsx`, `.epub`).
- [ ] **Le tableau depuis la ligne** : codé, à essayer après réinstallation et
      reconnexion. « trie par rareté », « combien de rares », « filtre
      légendaires », « montre tout », « ajoute une colonne prix », « exporte ça
      en excel », « annule ». Revoir à l'écran le total et les flèches sous un
      filtre.
- [x] (2026-12-15) **La page (`.odt`)** : codée, à essayer à l'écran. « nouvelle
      page » (ou « nouvelle lettre », « nouveau document ») dans la ligne,
      comme le tableau : aucun bouton, aucune app. Titre, sous-titre, gras,
      italique, liste (verbes sur la sélection, « # », « ## » et « - » en
      début de ligne), tout se garde seul sous le nom du titre, export Word
      et PDF (« exporte en word »). Un fichier venu d'ailleurs garde son
      original ; un `.odt` avec image, tableau ou note s'ouvre en lecture
      seule. Le Lecteur ouvre maintenant les `.odt`.
      À essayer : Entrée en fin de titre (le texte suit), Entrée sur une
      puce vide (sort de la liste), Ctrl+B / Ctrl+I, « exporte en word »,
      rouvrir un `.odt` fait dans LibreOffice. « annule » dans la ligne ne
      défait pas la frappe (Ctrl+Z le fait).

## Pour prendre de l'avance

Cinq idées d'avenir, indépendantes, plus grosses et moins précises que les
étapes ci-dessus. Ordre conseillé : reprendre exactement, dissoudre les apps,
puis comprendre.

- [ ] **Comprendre au lieu de reconnaître** : aujourd'hui des règles écrites
      (163 en français, 153 en anglais). Un petit modèle local qui traduit une
      phrase libre vers les capacités de Core, les règles en secours.
      - *Exemple :* « il fait trop clair » baisse la luminosité sans que la
        phrase soit prévue.
      - *À savoir :* un modèle à télécharger, qui prend de la mémoire et peut
        se tromper. Plus utile quand Core connaîtra plus d'actions.
- [ ] **Proposer au bon moment**, discrètement (« ce PDF va avec l'activité
      Thèse »).
      - *Exemple :* tu ouvres un PDF, Nashi propose de l'ajouter à l'activité,
        sans que tu demandes rien.
      - *À savoir :* le plus difficile est de ne pas devenir agaçant.
- [ ] **Dissoudre les apps** : chacune déclare ses verbes et ses contrôles à
      Core.
      - *Exemple :* « exporter », « mettre en pause » ou « nouvel onglet » se
        demandent depuis la ligne, sans chercher dans les menus.
      - *À savoir :* du travail dans chaque application, faisable une à la fois.
      - **Ce que deviennent Lieux et le Lecteur (décidé le 2026-12-15) :** ils
        ne disparaissent pas, ils deviennent des *surfaces*. On ne lance plus
        l'app, on dit ce qu'on veut et la surface apparaît. Le tableau et la
        page sont déjà faits comme ça. Le Lecteur reste l'endroit où
        s'affichent PDF, images et films ; Lieux reste l'endroit où sont les
        fichiers et dossiers ; l'Atelier, celui où l'on crée pages et
        tableaux (2026-12-15). Pas de fusion.
      - [ ] Étape 1 : retirer Lieux, le Lecteur et l'Atelier du lanceur ; ils n'existent
            que par la ligne (« montre mes documents », « ouvre thèse »), les
            activités et les fichiers récents.
            Comment on retrouve ses fichiers sans ouvrir Lieux (2026-12-15) :
            - par le nom : « montre mes documents », « ouvre thèse », « les
              fichiers de l'activité Thèse » ;
            - par les récents : « mes derniers fichiers », proposés dans la
              ligne comme les notes ;
            - par l'activité : elle garde ses fichiers et dossiers, les
              reprendre les ramène ;
            - ligne vide : suggestions « récents » et dossiers (documents,
              images, téléchargements) ;
            - pour parcourir : « montre mes dossiers » ouvre Lieux à la racine
              du dossier personnel. La navigation reste, on y entre par la
              ligne et non par une icône.
            À vérifier d'abord : ce que la ligne sait déjà dire pour les
            dossiers (« ouvre mes téléchargements », « trouve mes PDF »).
      - [ ] Étape 2 : verbes de Lieux déclarés à Core : « nouveau dossier »,
            « renomme… », « déplace ça dans… », « copie ça dans… », « mets à
            la corbeille », « montre les récents », « trie par date ».
      - [ ] Étape 3 : verbes du Lecteur hors tableau et page : PDF (« va à la
            page 12 », « cherche… »), film (« pause », « sous-titres »), image
            (« fais pivoter », « exporte en… »). Une surface à la fois.
- [x] (2026-12-14) **Reprendre exactement** : position, défilement, sélection.
      - (2026-12-14) Fait : reprendre une activité rouvre les fichiers et le
        dossier montrés à ce moment-là (Lecteur, Éditeur, Lieux), plus ceux du
        lancement.
      - (2026-12-14) Fait : le Lecteur rouvre un PDF à sa page, et un film ou
        un son de trois minutes et plus à sa position.
      - (2026-12-14) Fait : l'Éditeur rouvre un fichier au même curseur, avec la
        même sélection et le même défilement.
      - (2026-12-14) Fait : une page web reprise avec son activité redescend là
        où on l'avait laissée.
      - *Exemple :* reprendre une activité rouvre le PDF à la bonne page et le
        fichier à la bonne ligne, avec le texte sélectionné.
      - *À savoir :* avance application par application ; le Lecteur et
        l'Éditeur sont de bons premiers essais. Ni modèle ni nouveau service.
- [ ] **La voix**, puis la continuité entre appareils.
      - *Exemple :* parler à Airi au lieu de taper ; commencer sur une machine
        et finir sur l'autre.
      - *À savoir :* de loin le plus gros.
