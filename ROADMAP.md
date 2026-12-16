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

Nettoyée le 2026-12-10, puis le 2026-12-13 après Calme. Le détail de chaque ligne cochée auparavant reste
lisible avec `git show 441ada2:ROADMAP.md`.

## Par où commencer

1. Une semaine d'usage réel, en notant chaque retour dans le journal.
2. Essais restants : Airi, les actions en chaîne par Nashi Core, installation
   `minimal`, Orca.

## À faire

### Calme, le bureau minimaliste

Maquette approuvée : `design/calme/index.html` (locale). Six ruptures, dans
l'ordre : le shell, les activités, la mémoire, les objets et verbes, puis la
voix et un LLM local facultatif. L'ancien bureau (`old/`) a été retiré le
2026-12-14 : il reste dans l'historique Git.

- [ ] **[+]** Interface éphémère, ensuite : une app déclare ses propres
      contrôles par D-Bus (le Lecteur d'abord, avec la position de lecture)
- [ ] **[+]** Mémoire, ensuite : une page dans Réglages (pause, durée, tout
      oublier) ; les fichiers ouverts par les apps tierces (recently-used.xbel)
- [ ] **[+]** Activités, ensuite : fenêtres remises à leur place
- [ ] **[T]** L'Atelier (`nashi-atelier`) : « nouvelle page » et « nouveau
      tableau » l'ouvrent ; un `.odt` ou un `.ods` ouvert depuis Lieux ou le
      Lecteur y arrive ; rien d'écrit avant qu'on tape
- [ ] **[T]** Tableau : « nouveau tableau », saisie, tri, fichier
      rouvert depuis Lieux, puis dans LibreOffice
- [ ] **[T]** Tableau depuis la ligne : « trie par rareté », « combien de
      rares », « filtre légendaires », « ajoute une colonne prix », « exporte ça
      en excel », « annule »
- [ ] **[T]** La page (`.odt`) : « nouvelle page », titre, gras, liste, export
      Word et PDF ; rouvrir un `.odt` fait dans LibreOffice

### Installation et connexion

- [ ] **[T]** Installation `minimal`, sans `plasma-workspace`
- [ ] **[+]** « Changer d'utilisateur » : greetd ne sait pas ouvrir une seconde
      session, à revoir avec Nashi Login Manager

### À essayer dans la session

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
      À suivre : Nashi Web (YouTube, Wikipédia…), voix, permissions
- [ ] **[T]** Réglages : modifier un raccourci, changer de méthode de saisie
- [ ] **[T]** Extinction avec des applications ouvertes, XWayland compris
- [ ] **[T]** Mosaïque à la souris
- [ ] **[T]** Partage d'écran dans OBS (Discord fonctionne)
- [ ] **[T]** XWayland avec fcitx5 ; sélecteur de fichiers d'un Flatpak

### Matériel


### Airi

- [ ] **[T]** Reprise de ses vraies données et usage dans la session
- [ ] **[T]** Démarrage à la demande après installation
- [ ] **[T]** Page Airi des Réglages et rappels
- [ ] **[T]** Relire ses phrases à l'usage et les ajuster
- [ ] **[+]** Phase 4 : voix locale
- [ ] **[+]** Phase 5 : validation
- [ ] **[+]** Phase 6 : `llama.cpp` en extension facultative

### Nashi Spatial

Les fenêtres deviennent des surfaces que le bureau dispose seul : Focus,
Coexistence, Dormant, puis Hibernation. Activé par défaut, avec toujours un
mode traditionnel (Réglages › Fenêtres).

- [ ] **[+]** Coins arrondis pour les applications tierces (effet KWin en C++)
- [ ] **[+]** Phase 4 : hibernation et restauration des activités

### Qualité et diffusion

- [ ] **[+]** Accessibilité : essai réel avec Orca
- [ ] **[+]** Mesurer la mémoire et le démarrage du bureau complet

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

### Validé à l'usage (2026-12-14)

- Calme : écran de repos et ligne d'intention, bord du haut, connexion, verrouillage, « Pendant ton absence », démarrage, arrêt et accueil
- Calme : activités, mémoire, objets et verbes, contrôle éphémère, journal de confiance
- Nashi Web, Notes, Agenda, Photos et Éditeur ; la question de permission quand un autre programme demande une action sensible
- Réglages › Démarrage avec `pkexec`, KWallet à la connexion, Wi-Fi depuis l'écran de connexion
- Reprendre exactement : page des PDF, position des films, curseur dans l'Éditeur, défilement des pages reprises (compilé et testé, à confirmer à l'usage)

### Validé à l'usage (2026-12-11 et 2026-12-12)

- Réglages : plus de dock, de panneau ni d'espaces (page « Bureau » réduite à la ligne qui se cache)
- ISO reconstruite sur le portable : session live, installation complète avec et sans connexion automatique, déconnexion, Airi dans l'installateur — validé le 2026-12-12 sur le portable et le PC principal
- L'installateur ajoute `[nashi]` et initialise le trousseau de pacman — validé le 2026-12-12 sur le portable et le PC principal
- Écran de démarrage et d'arrêt dans l'univers — validé le 2026-12-12 sur le portable et le PC principal
- Connexion et verrouillage au style Vision, veille comprise ; le mot de passe doit répondre au réveil — validé le 2026-12-11 sur le PC principal
- Bascules : barre ou dock (Meta+Maj+D), panneau Vision ou barre classique (Meta+Maj+T), avec des fenêtres ouvertes ; Alt+P — validé le 2026-12-11 sur le PC principal
- Espaces automatiques : terminal et éditeur → « Travail », navigateur → « Web », espace vide quitté retiré ; interrupteur dans Réglages › Bureau — validé le 2026-12-11 sur le PC principal
- Nashi Core, étape 1 : volume, luminosité, « éteins » (demande un oui), Airi qui agit par `org.nashi.Core` — validé le 2026-12-11
- Nashi Core, étape 2 : les réponses de la barre viennent de Core — « volume 30 », « heure », « agenda », « cpu » (terminer demande un oui), « wifi » (liste, connexion, mot de passe → Pulse), « pause », plein écran et sous-titres, « page 3 » et « cherche … » dans un PDF, « capture », « extrais … » — validé le 2026-12-11
- Nashi Core, étape 3 : contexte partagé. « volume 30 » dans la barre puis « encore » ou « mets plutôt 40 » à Airi (et l'inverse) ; « annule » ou « défais » défait le dernier réglage (volume, luminosité, Wi-Fi, Bluetooth, thème, accent, mode calme, lecture) dans la barre et chez Airi — validé le 2026-12-11
- Nouveaux raccourcis (Meta+Q, Meta+Entrée, Meta+E, Meta+I, Meta+↑/↓, Meta+Maj+1 à 9) et leur liste dans Réglages › Raccourcis — validé le 2026-12-11 sur le PC principal
- Hibernation — validé le 2026-12-11 sur le PC principal
- Écran branché et débranché à chaud, barre et dock sur plusieurs écrans — validé le 2026-12-12 sur le portable et le PC principal
- Appairage Bluetooth avec code — validé le 2026-12-12 sur le portable et le PC principal
- Imprimante réelle avec un serveur CUPS : ajout, page de test, impression d'un PDF — validé le 2026-12-12 sur le portable et le PC principal
- Clés USB : montage, éjection, montage automatique — validé le 2026-12-11 sur le PC principal, avec un disque externe USB 3.0
- Nashi Disques et Nashi USB : écriture, formatage et partitionnement sur un vrai support — validé le 2026-12-12 sur le portable et le PC principal
- Gestes sur un pavé tactile — validé le 2026-12-12 sur le portable et le PC principal
- Depuis la barre « Demande » : actions (son, luminosité, Bluetooth, Wi-Fi, espaces, verrouillage, veille, extinction), « oui » et choix, fermeture d'applications, rappels, espace de travail, ouverture d'un fichier — validé le 2026-12-11 sur le PC principal
- Nashi Spatial, phase 1 : Meta+Maj+E ou Réglages › Fenêtres (activer, mémorisé), Meta+Maj+F (Focus), Meta+Maj+Page préc./suiv. (taille), Meta+Maj+L (verrouiller), réduire pour Dormant ; menu du dock et vue d'ensemble ; plein écran, dialogues, XWayland, Firefox, deux écrans — validé le 2026-12-11 sur le PC principal (portable à vérifier)
- Nashi Spatial, phase 2 : sans barres de titre, transitions, pastille de contrôles dans la marge au-dessus de chaque surface ; barres de titre rendues à la désactivation — validé le 2026-12-11 sur le PC principal
- Nashi Spatial, phase 3 : Airi et la barre « Demande » (focus, réduire, ramener, plus ou moins de place, à gauche ou à droite, ensemble, verrouiller la disposition), en français et en anglais — validé le 2026-12-11 sur le PC principal
- Signer les paquets du dépôt `[nashi]` — fait le 2026-12-12 (clé `nashi-keyring`, secret `NASHI_SIGNING_KEY` à ajouter dans GitHub)
- Découper les gros fichiers (`terminalwindow.cpp`, `apps/files/qml/Main.qml`, `apps/media/qml/Main.qml`) — fait le 2026-12-12
- Numéros de version et journal des changements — fait le 2026-12-12 (0.2.0, `CHANGELOG.md`)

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
| 2026-12-13 | Ménage après Calme : code mort du dock, de Pulse et du lanceur retiré (favoris, compteur de mises à jour, recherche du dock, bibliothèque de fonds), feuille de route et documentation remises à jour |
