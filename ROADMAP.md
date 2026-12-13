# Feuille de route Nashi DE

Objectif : un environnement de bureau basé sur Qt 6, KDE Frameworks 6 et KWin,
qui s'installe et fonctionne **sans le bureau Plasma**.

## Comment suivre

- Ce qui reste à faire est en haut, ce qui est fait est résumé plus bas.
- Repères : **[C]** constaté dans le code ou les journaux, **[T]** à essayer
  (peut-être déjà fonctionnel), **[+]** amélioration ou ajout.
- Un essai réussi : retirer la ligne de « À faire » et, si besoin, compléter
  « Fait » avec la date.
- Un essai raté reste ici, avec une note sur ce qui a été observé.

Nettoyée le 2026-12-10. Le détail de chaque ligne cochée auparavant reste
lisible avec `git show 441ada2:ROADMAP.md`.

## Par où commencer

1. Réglages › Démarrage avec le vrai `pkexec`, et KWallet à la connexion.
2. Une semaine d'usage réel, en notant chaque retour dans le journal.
3. Essais restants : Wi-Fi depuis l'écran de connexion, installation
   `minimal`, Orca.

## À faire

### Calme, le bureau minimaliste

Maquette approuvée : `design/calme/index.html` (locale). Six ruptures, dans
l'ordre : le shell, les activités, la mémoire, les objets et verbes, puis la
voix et un LLM local facultatif. L'ancien bureau est dans `old/`.

- [ ] **[T]** Étape 1, le shell : écran de repos (heure, date, une ligne),
      ligne d'intention et lumière d'Airi (respire, grandit à l'écriture, se
      réchauffe quand une notification attend), bord du haut au pointeur
      (heure, notifications, batterie, réseau, « repos »), contrôle éphémère
      (touches de volume, luminosité, micro ; « volume 30 »), réponse au-dessus
      de la ligne, un seul espace au démarrage
- [ ] **[T]** Dans la ligne : « apps », « notifications », « arrière-plan »
      (menus des applications), « presse-papiers », mot de passe d'un Wi-Fi
      protégé, Meta pour ouvrir la ligne
- [x] **[+]** Réglages : plus de dock, de panneau ni d'espaces (page « Bureau »
      réduite à la ligne qui se cache)
- [ ] **[T]** Connexion, verrouillage, démarrage et accueil en Calme, avec Airi
      légère et vivante (maquette `design/calme/ecrans.html` approuvée) :
      vérifier sur une vraie machine la connexion (greetd), le verrouillage,
      le démarrage et l'arrêt (reconstruire l'initramfs après
      `sudo cmake --install build`), la phrase d'un disque chiffré, l'arrivée
      sur le bureau et l'accueil (`nashi-settings --welcome`)
- [ ] **[T]** Étape 2, les activités, à la place des espaces : « nouvelle
      activité Thèse », « range », « reprends l'activité Thèse » (ou taper
      « thè »), « activités », « renomme l'activité en … », « oublie
      l'activité … ». Vérifier sur une vraie session : apps Nashi relancées
      avec leurs fichiers, terminal dans son dossier, pages de Nashi Web,
      apps tierces relancées, proposition de reprise sur l'écran de repos
      (aussi après une session coupée), nom de l'activité dans le bord du haut
- [ ] **[T]** Étape 3, la mémoire : « qu'est-ce que je faisais mardi
      après-midi », « ma journée d'hier », « retrouve le pdf de mardi »,
      « ne retiens rien » / « reprends la mémoire » (le bord du haut le dit),
      « oublie la dernière heure ». À vérifier après quelques jours de vraie
      utilisation : ce qui est retenu, les lignes qui rouvrent
- [ ] **[T]** Étape 4, les objets et les verbes : taper « ça » (le fichier de
      la dernière fenêtre, la page de Nashi Web, sinon un téléchargement
      récent ou le dernier texte copié) ; « compresse ça », « envoie ça à
      … », « imprime ça », « renomme ça en … », « range ça dans Documents »,
      « où est ça », « note ça », « mets ça à la corbeille », puis « annule ».
      À vérifier sur une vraie session : le fichier vu dans chaque app Nashi,
      le courriel (xdg-email), l'impression
- [ ] **[T]** Étape 5, l'interface éphémère générée : « son », « bluetooth »,
      « wifi », « thème », « accent », « notifications », « veilleuse »,
      « micro », « ce qui joue » ; touches de volume, de luminosité et du
      micro ; « allume la veilleuse », « coupe le micro » ; glisser puis
      « annule ». À vérifier sur une vraie session : le clavier dans le
      contrôle ouvert depuis la ligne (KWin et layer-shell), le Wi-Fi protégé
      qui passe à la ligne, le jumelage Bluetooth
- [ ] **[T]** Étape 6, le journal de confiance : « qu'as-tu fait ? », « qu'as-tu
      fait hier », « journal » ; « défaire » sur une ligne, Entrée, Échap. À
      vérifier sur une vraie session : le clavier dans l'écran du journal
      (couche Overlay, clavier exclusif), une demande d'un script par
      `org.nashi.Core` (autorisée, refusée) qui s'y écrit
- [ ] **[+]** Interface éphémère, ensuite : une app déclare ses propres
      contrôles par D-Bus (Nashi Media d'abord, avec la position de lecture)
- [ ] **[+]** Mémoire, ensuite : une page dans Réglages (pause, durée, tout
      oublier) ; les fichiers ouverts par les apps tierces (recently-used.xbel)
- [ ] **[+]** Activités, ensuite : que chaque app Nashi garde son état exact
      (onglets, position dans le fichier) ; fenêtres remises à leur place

### Installation et connexion

- [x] **[T]** ISO reconstruite sur le portable : session live, installation
      complète avec et sans connexion automatique, déconnexion, Airi dans
      l'installateur —
      validé le 2026-12-12 sur le portable et le PC principal
- [x] **[T]** L'installateur ajoute `[nashi]` et initialise le trousseau de
      pacman —
      validé le 2026-12-12 sur le portable et le PC principal
- [ ] **[T]** Réglages › Démarrage : changer la connexion automatique, le fond
      et l'horloge avec le vrai `pkexec`, puis redémarrer
- [ ] **[T]** Trousseau KWallet déverrouillé à la connexion (service PAM
      `nashi-greeter`)
- [ ] **[T]** Wi-Fi depuis l'écran de connexion
- [x] **[T]** Écran de démarrage et d'arrêt dans l'univers —
      validé le 2026-12-12 sur le portable et le PC principal
- [ ] **[T]** Airi (robot Vision 4) : à droite de la barre, qui se rétrécit avec
      des fenêtres et se cache avec elle ; états écoute, réflexion, content ;
      endormie au verrouillage, qui fait la tête au mauvais mot de passe
      (connexion et verrouillage) ; interrupteur dans Réglages › Airi
- [ ] **[T]** Installation `minimal`, sans `plasma-workspace`
- [ ] **[+]** « Changer d'utilisateur » : greetd ne sait pas ouvrir une seconde
      session, à revoir avec Nashi Login Manager

### À essayer dans la session

- [x] **[T]** Connexion et verrouillage au style Vision, veille comprise ; le
      mot de passe doit répondre au réveil — validé le 2026-12-11 sur le PC principal
- [ ] **[T]** « Pendant ton absence » : verrouiller, recevoir une notification,
      déverrouiller
- [ ] **[T]** Pulse et accueil : boutons, curseurs, Wi-Fi, cartes, autonomie,
      mises à jour en attente, icônes de zone de notification (clic et clic
      droit), choix de session, petit écran
- [ ] **[T]** Barre « Demande », demande par demande : volume, luminosité,
      lumière nuit, agenda, « cpu », « wifi », Bluetooth, PDF, vidéo,
      sous-titres, capture, vrai téléchargement
- [x] **[T]** Bascules : barre ou dock (Meta+Maj+D), panneau Vision ou barre
      classique (Meta+Maj+T), avec des fenêtres ouvertes ; Alt+P —
      validé le 2026-12-11 sur le PC principal
- [ ] **[T]** Espaces : Meta+1 à Meta+9, renommage, fenêtres qui suivent
- [x] **[T]** Espaces automatiques : terminal et éditeur → « Travail »,
      navigateur → « Web », espace vide quitté retiré ; interrupteur dans
      Réglages › Bureau — validé le 2026-12-11 sur le PC principal
- [x] **[T]** Nashi Core, étape 1 : volume, luminosité, « éteins » (demande un oui),
      Airi qui agit par `org.nashi.Core` — validé le 2026-12-11
- [ ] **[T]** Nashi Core, étape 2 : les réponses de la barre viennent de Core —
      « volume 30 », « heure », « agenda », « cpu » (terminer demande un oui),
      « wifi » (liste, connexion, mot de passe → Pulse), « pause », plein écran et
      sous-titres, « page 3 » et « cherche … » dans un PDF, « capture »,
      « extrais … » — validé le 2026-12-11
- [ ] **[T]** Nashi Core, étape 3 : contexte partagé. « volume 30 » dans la barre
      puis « encore » ou « mets plutôt 40 » à Airi (et l'inverse) ; « annule »
      ou « défais » défait le dernier réglage (volume, luminosité, Wi-Fi,
      Bluetooth, thème, accent, mode calme, lecture) dans la barre et chez
      Airi — validé le 2026-12-11
- [ ] **[T]** Nashi Core, étape 4 : Spatial par Core. « active Spatial » /
      « désactive Spatial » (se défait par « annule ») ; « montre mes
      surfaces » liste les surfaces et leur état, un clic ramène la surface au
      premier plan ; « réduis X », « agrandis X », « verrouille la disposition »
      se défont par « annule » ; « ouvre downloads dans le terminal »
- [ ] **[T]** Nashi Core, étape 5 : enchaîner plusieurs actions. « ferme tout et
      garde Netflix » (liste ce qui sera fermé, demande un oui), « ferme
      Discord et arrête ses processus » (le processus et ses enfants), « ouvre
      Netflix et mets le focus dessus », « ferme Steam et Discord » ; une
      étape qui échoue arrête la suite ; la suite d'une question attend le oui.
      À suivre : Nashi Web (YouTube, Wikipédia…), voix, Pulse, permissions
- [ ] **[T]** Nashi Web, étape 1 : « YouTube » ou « ouvre Wikipédia » ouvre une page
      sans barre d'adresse ni onglets (survol du haut : précédent, suivant,
      actualiser, fermer) ; « recherche Qt 6 » ou une ligne « Rechercher … sur le
      web » ; « page précédente », « actualise YouTube », « ferme la page »,
      « mets YouTube à droite », « montre mes pages » ; téléchargements dans
      Téléchargements ; Chromium isolé (permissions refusées). À suivre :
      favoris, historique, navigation privée, fenêtre de permissions
- [ ] **[T]** Apps natives comme capacités (Notes, Agenda, Photos) : « note : acheter
      du café » (se défait par « annule »), « mes notes », « cherche dans mes notes
      recette », « ajoute un rendez-vous demain à 14h dentiste » (se défait),
      « mes dernières photos » ; réponses dans la barre, sans ouvrir de fenêtre
- [ ] **[T]** Permissions de Nashi Core : un autre programme qui demande une
      action sensible par `org.nashi.Core` (éteindre, fermer une application)
      fait apparaître la question du bureau (Refuser, Autoriser une fois,
      Toujours autoriser) ; « Toujours » apparaît dans Réglages › Permissions
      et se retire ; Airi et la barre ne demandent rien de plus
- [ ] **[T]** Réglages : modifier un raccourci, changer de méthode de saisie
- [x] **[T]** Nouveaux raccourcis (Meta+Q, Meta+Entrée, Meta+E, Meta+I,
      Meta+↑/↓, Meta+Maj+1 à 9) et leur liste dans Réglages › Raccourcis —
      validé le 2026-12-11 sur le PC principal
- [ ] **[T]** Nashi Flow « nuit » et couleurs réelles de la veilleuse
- [ ] **[T]** Lanceur : ouvrir un fichier trouvé par la recherche
- [ ] **[T]** Usage réel de Nashi Notes et Nashi Editor
- [ ] **[T]** Extinction avec des applications ouvertes, XWayland compris
- [ ] **[T]** Mosaïque à la souris
- [ ] **[T]** Partage d'écran dans OBS (Discord fonctionne)
- [ ] **[T]** XWayland avec fcitx5 ; sélecteur de fichiers d'un Flatpak

### Matériel

- [x] **[T]** Hibernation — validé le 2026-12-11 sur le PC principal
- [x] **[T]** Écran branché et débranché à chaud, barre et dock sur plusieurs
      écrans —
      validé le 2026-12-12 sur le portable et le PC principal
- [x] **[T]** Appairage Bluetooth avec code —
      validé le 2026-12-12 sur le portable et le PC principal
- [x] **[T]** Imprimante réelle avec un serveur CUPS : ajout, page de test,
      impression d'un PDF —
      validé le 2026-12-12 sur le portable et le PC principal
- [x] **[T]** Clés USB : montage, éjection, montage automatique — validé le
      2026-12-11 sur le PC principal, avec un disque externe USB 3.0
- [x] **[T]** Nashi Disques et Nashi USB : écriture, formatage et
      partitionnement sur un vrai support —
      validé le 2026-12-12 sur le portable et le PC principal
- [x] **[T]** Gestes sur un pavé tactile —
      validé le 2026-12-12 sur le portable et le PC principal

### Airi

- [ ] **[T]** Reprise de ses vraies données et usage dans la session
- [ ] **[T]** Démarrage à la demande après installation
- [x] **[T]** Depuis la barre « Demande » : actions (son, luminosité, Bluetooth,
      Wi-Fi, espaces, verrouillage, veille, extinction), « oui » et choix,
      fermeture d'applications, rappels, espace de travail, ouverture d'un
      fichier — validé le 2026-12-11 sur le PC principal
- [ ] **[T]** Page Airi des Réglages, bouton et rappels de Pulse
- [ ] **[T]** Relire ses phrases à l'usage et les ajuster
- [ ] **[+]** Phase 4 : voix locale
- [ ] **[+]** Phase 5 : validation
- [ ] **[+]** Phase 6 : `llama.cpp` en extension facultative

### Nashi Spatial

Les fenêtres deviennent des surfaces que le bureau dispose seul : Focus,
Coexistence, Dormant, puis Hibernation. Désactivé tant que la phase 1 n'est
pas validée, avec toujours un mode traditionnel.

- [x] **[T]** Phase 1 sur le portable : Meta+Maj+E ou Réglages › Fenêtres
      (activer, mémorisé),
      Meta+Maj+F (Focus), Meta+Maj+Page préc./suiv. (taille), Meta+Maj+L
      (verrouiller), réduire pour Dormant ; menu du dock et vue d'ensemble ;
      plein écran, dialogues, XWayland, Firefox, deux écrans —
      validé le 2026-12-11 sur le PC principal (portable à vérifier)
- [x] **[T]** Phase 2 (codée) : sans barres de titre, transitions, pastille de
      contrôles dans la marge au-dessus de chaque surface ; barres de titre
      rendues à la désactivation —
      validé le 2026-12-11 sur le PC principal
- [ ] **[+]** Coins arrondis pour les applications tierces (effet KWin en C++)
- [x] **[T]** Phase 3 (codée) : Airi et la barre « Demande » (focus, réduire,
      ramener, plus ou moins de place, à gauche ou à droite, ensemble,
      verrouiller la disposition), en français et en anglais —
      validé le 2026-12-11 sur le PC principal
- [ ] **[+]** Phase 4 : hibernation et restauration des activités

### Qualité et diffusion

- [ ] **[C]** Icônes grisées dans les applications du lanceur : à identifier
      avec une capture
- [x] **[+]** Signer les paquets du dépôt `[nashi]` — fait le 2026-12-12 (clé
      `nashi-keyring`, secret `NASHI_SIGNING_KEY` à ajouter dans GitHub)
- [ ] **[+]** Accessibilité : essai réel avec Orca
- [x] **[+]** Découper les gros fichiers (`terminalwindow.cpp`,
      `apps/files/qml/Main.qml`, `apps/media/qml/Main.qml`) — fait le
      2026-12-12
- [ ] **[+]** Mesurer la mémoire et le démarrage du bureau complet
- [x] **[+]** Numéros de version et journal des changements — fait le
      2026-12-12 (0.2.0, `CHANGELOG.md`)

## Fait

### Bureau

- Barre du haut, dock, lanceur avec recherche (fichiers, calculs, actions),
  panneaux, notifications, Alt+Tab, gestes, règles de fenêtres, assistant au
  premier lancement — du 2026-12-03 au 2026-12-05
- Multi-écran (fond, barre et dock par écran), veilleuse — 2026-12-05
- Migration de Nashi Vision dans Nashi DE, sans seconde session : palette,
  barre « Demande », Pulse, accueil, panneau du haut, espaces nommés,
  connexion, verrouillage, Nashi Flow « nuit » — du 2026-12-08 au 2026-12-10
- Barre « Demande » comme dans la maquette (une seule barre, qui se resserre
  devant les fenêtres), validée à l'usage le 2026-12-10

### Applications

- Fichiers (conflits, archives, annulation, partages réseau), Terminal,
  Réglages, Calendrier, Calculatrice, Notes
- Photos, PDF, Média, Éditeur, Archive, Capture, Moniteur
- Disques et USB — 2026-12-06 ; Torrent, validé à l'usage le 2026-12-10
- Airi native en C++/Qt 6, phases 1 à 3 : intentions en français et anglais,
  actions système avec confirmation, service D-Bus — 2026-12-09

### Indépendance vis-à-vis de Plasma

- Pages Nashi à la place des modules de KDE : comptes, démarrage, écran de
  connexion, verrouillage, imprimantes, raccourcis, méthode de saisie
- Style Qt, thème d'icônes, schéma de couleurs, menu des applications,
  portails, sélecteur de fichiers : fournis par Nashi
- Nashi Login Manager sur `greetd` à la place de Plasma Login Manager et SDDM
- Écrans de verrouillage et de démarrage (Plymouth) Nashi
- Dépendances listées dans `DEPENDANCES.md`

### Session et matériel, vérifiés à l'usage

- Relance du shell après un plantage sans fermer la session
- Verrouillage manuel, automatique et avant la veille ; veille et réveil
- Wi-Fi, touches de luminosité, captures d'écran
- Partage d'écran avec Discord, sélecteur de fichiers dans Firefox, saisie
  japonaise avec fcitx5

### Qualité et diffusion

- README avec captures, PKGBUILD Arch, ISO live et `nashi-install`
- Dépôt pacman `[nashi]` publié par GitHub Actions à chaque envoi
- Intégration continue (compilation et tests)
- Traductions anglais et français
- Accessibilité au clavier : NashiKit, lanceur, notifications, sélecteur de
  fenêtres, menu du bureau

## Décisions

- **Composants conservés** : KWin, KDE Frameworks, KScreenLocker, PowerDevil,
  libkscreen et l'agent polkit. Les réécrire coûterait très cher ; certains
  peuvent tirer des paquets Plasma.
- **Configuration partagée avec Plasma** (énergie, écrans, verrouillage) :
  assumée. La séparer demanderait un `XDG_CONFIG_HOME` propre à Nashi, que
  subiraient aussi les applications tierces (`session/README.md`).

## Journal

Retours dans Plasma, problèmes rencontrés, décisions.

| Date | Note |
|---|---|
| 2026-12-03 | Création de la feuille de route |
| 2026-12-05 | Lanceur sur Meta et Alt+F1 en reprenant l'action `plasmashell`, comme les touches de volume avec `kmix` : pas de conflit avec Plasma sur le même compte |
| 2026-12-05 | Sélecteur de fichiers Nashi (`NFileDialog`, NashiKit) partout : plus aucun dialogue de fichiers du système |
| 2026-12-05 | Nashi DE reste installable sur une Arch ordinaire, Nashi OS viendra par-dessus |
| 2026-12-06 | Essai sur portable réel sans `plasma-desktop` : session fonctionnelle. Verrouillage et veille tombaient sur l'écran de secours de KScreenLocker : Nashi fournit maintenant le sien (`data/lockscreen`). Entrée « Plasma (Wayland) » choisie par erreur : le script d'installation préchoisit Nashi |
| 2026-12-06 | Nashi Disques et Nashi USB ajoutées, absentes de la maquette |
| 2026-12-06 | Dock : Nashi Settings devient une application épinglée ; l'assistant d'accueil devient l'application `org.nashi.Welcome` |
| 2026-12-10 | Une fenêtre fermée restait connue du shell le temps de son animation (pont KWin) : corrigé |
| 2026-12-10 | Une nuit en veille : l'écran de verrouillage ne réagissait plus au mot de passe (Entrée avant la demande de PAM) ; corrigé |
