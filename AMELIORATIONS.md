# Améliorations

Ce qui **existe déjà et marche mal, ou pas assez bien**. Ce qui reste à construire
ou à essayer est dans [ROADMAP.md](ROADMAP.md). Les explications et les preuves sont
dans l'[analyse du 24 décembre 2026](docs/ANALYSE-2026-12-24.md).

Chaque point a un numéro, qu'on cite dans les commits (« A5 »). Un point réglé est
retiré ; les numéros ne sont pas réutilisés. **S** : une séance, **M** : quelques
séances, **L** : un gros chantier. **[D]** : décision à prendre avant de coder.

## Défauts

- **A1 · S** L'entrée de démarrage « Nashi OS (secours) » charge un fichier qu'Arch ne
  fabrique plus : elle ne peut pas démarrer.
- **A2 · S** Un paquet recompilé pour une nouvelle version de KWin garde le même numéro :
  pacman ne le propose pas, et les coins restent carrés.
- **A3 · S** La CI recompile tout à chaque contrôle : `cmp` manque dans son conteneur
  (`diffutils`).
- **A4 · S** La CI ne compile pas l'effet des coins arrondis pendant les tests, et son
  absence ne provoque aucune erreur.
- **A5 · S** Notifications à l'envers : l'écran de repos montre la plus ancienne non lue,
  la ligne les six plus anciennes. Le test est à corriger aussi.
- **A6 · S** « Bannières de notification » et « c'est Airi qui les dit » n'ont aucun
  effet : les brancher ou les retirer.
- **A7 · S** Retirer les douze préférences d'anciens bureaux que plus rien ne lit
  (dock, styles de barre, horloge du bureau…).
- **A8 [D] · S** Espaces de travail : Calme n'en a qu'un, mais Réglages et 18 raccourcis
  en parlent encore. Les retirer, ou faire revenir les espaces.
- **A9 · S** Notifications gardées sans limite en mémoire ; leur titre peut finir dans
  le journal de session.
- **A10 · S** La police Ubuntu est demandée par son nom, mais facultative dans le paquet.
- **A11 · S** `tools/test/install-arch.sh` n'installe pas de quoi compiler le Store et
  Torrent.
- **A12 · S** Store : montrer les dépendances venues de l'AUR dès la première
  installation.
- **A13 · S** Torrent et les tableaux peuvent encore retenir le bureau 300 à 500 ms.

## Calme : moins cacher

Ce sont des constats. Les réponses se décident avant de coder, avec une maquette.

- **A14 [D] · M** L'heure, la batterie, le réseau et les notifications sont invisibles
  pendant qu'on travaille.
- **A15 [D] · M** Une notification ordinaire ne montre aucun texte.
- **A16 [D] · M** Aucune liste visible des fenêtres ouvertes ; une fenêtre réduite est
  difficile à retrouver.
- **A17 · S** Taper le nom d'une application ouverte la relance au lieu de ramener sa
  fenêtre.
- **A18 · S** La ligne ne comprend pas « fenêtres », « mes fenêtres », « raccourcis »,
  « tutoriel ».
- **A19 · M** Rien n'apprend à se servir de Calme : la touche Meta, Alt+Tab et le bord du
  haut ne sont annoncés nulle part ; « aide » renvoie à `/aide`.
- **A20 [D] · S** La ligne se cache par défaut derrière une fenêtre agrandie.
- **A21 [D] · M** Les boutons des fenêtres et les verbes des applications n'apparaissent
  souvent qu'au survol.
- **A22 [D] · S** Le bouton du kit est un mot sans forme : rien ne dit qu'il se clique.
- **A23 · S** Alt+Tab ne montre que du texte, alors que Réglages parle de vignettes.
- **A24 [D] · M** Un deuxième écran n'a ni heure ni ligne.
- **A25 · M** Mises à jour : rien ne les annonce, et celle du système ouvre un terminal.

## Accessibilité

- **A26 · M** Rendre au clavier tout ce qui se clique : écran de repos, bord du haut,
  Réglages, bienvenue, installateur, Torrent, Éditeur, pages du PDF, Store.
- **A27 · M** Un réglage de la taille du texte pour tout Nashi ; revoir les textes de 11
  à 13 px.
- **A28 · S** Traits et fonds d'interrupteurs trop pâles (contraste de 1,2 à 1,4).
- **A29 · S** Les contrôles éphémères disparaissent après 2,6 ou 6 s : trop court.
- **A30 · S** Vérifier que le texte de la ligne reste lisible sur une fenêtre claire en
  thème sombre, et lui donner un fond sinon.
- **A31 · S** Page Accessibilité : elle n'a que deux interrupteurs.

## Code et outils

- **A32 · M** Réglages (14 100 lignes) : l'organiser en modules.
- **A33 [D] · L** Core tourne dans le bureau : si l'un tombe, l'autre aussi. Voir si un
  processus à part vaut le coût.
- **A34 · S** Ajouter ShellCheck et une analyse statique (C++ et QML) à la CI.
- **A35 · S** `tools/test/` : expliquer ce que font les deux scripts, ou les retirer.
- **A36 · S** Captures d'écran du README : elles datent du 14 décembre.
- **A37 · S** Résumer les phases d'Airi dans [ARCHITECTURE.md](ARCHITECTURE.md).
- **A38 · S** Trier les anciennes maquettes de `design/` (local, jamais publié).
