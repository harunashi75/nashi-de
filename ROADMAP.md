# Feuille de route Nashi DE

Objectif : un environnement de bureau basé sur Qt 6, KDE Frameworks 6 et KWin,
qui s'installe et fonctionne **sans le bureau Plasma**.

## Comment suivre

- Ce fichier donne la **direction** et les **essais** à faire à l'usage.
- Ce qu'il reste à **construire** est dans [AMELIORATIONS.md](AMELIORATIONS.md),
  la seule liste de travail.
- Le **bilan complet** (structure, fait, reste, ménage, risques) est dans
  [docs/ETAT-DES-LIEUX.md](docs/ETAT-DES-LIEUX.md).
- Ce qui est **fait** est dans le [CHANGELOG](CHANGELOG.md) et dans Git. La
  feuille de route d'avant le ménage du 2026-12-16 (avec « Fait » et le
  journal) : `git show e80668f:ROADMAP.md`.
- Un essai réussi : retirer la ligne. Un essai raté reste ici, avec une note
  sur ce qui a été observé.

## Direction

- **Calme** : un bureau minimaliste. Une ligne d'intention, des activités, de
  la mémoire, des objets et des verbes, des contrôles éphémères.
- **Nashi Core** : le moteur d'actions. La ligne et Airi passent par lui.
- **Nashi Spatial** : les fenêtres deviennent des surfaces que le bureau
  dispose seul (Focus, Coexistence, Dormant, puis Hibernation). Toujours un
  mode traditionnel (Réglages › Fenêtres).
- **Airi** : l'IA compagnon de Nashi, voix et présence. Aucune IA distante
  obligatoire.
- **Surfaces** : Lieux retrouve, le Lecteur consulte, l'Atelier crée. On y
  arrive par la ligne, pas par une icône.

## Par où commencer

1. Une semaine d'usage réel, en notant chaque retour ici.
2. Les essais ci-dessous, puis la fiabilité (voir AMELIORATIONS.md, section 1).

## Essais à faire

Repères : **[T]** à essayer (peut-être déjà fonctionnel).

### Calme et l'Atelier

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

### Installation

- [ ] **[T]** Installation `minimal`, sans `plasma-workspace`

### Dans la session

- [ ] **[T]** Nashi Core, étape 4 : Spatial par Core. « active Spatial » /
      « désactive Spatial » (se défait par « annule ») ; « montre mes
      surfaces » liste les surfaces et leur état, un clic ramène la surface au
      premier plan ; « réduis X », « agrandis X », « verrouille la disposition »
      se défont par « annule » ; « ouvre downloads dans le terminal »
- [ ] **[T]** Nashi Core, étape 5 : enchaîner plusieurs actions. « ferme tout et
      garde Netflix » (liste ce qui sera fermé, demande un oui), « ferme
      Discord et arrête ses processus » (le processus et ses enfants), « ouvre
      Netflix et mets le focus dessus », « ferme Steam et Discord » ; une
      étape qui échoue arrête la suite ; la suite d'une question attend le oui
- [ ] **[T]** Réglages : modifier un raccourci, changer de méthode de saisie
- [ ] **[T]** Extinction avec des applications ouvertes, XWayland compris
- [ ] **[T]** Mosaïque à la souris
- [ ] **[T]** Partage d'écran dans OBS (Discord fonctionne)
- [ ] **[T]** XWayland avec fcitx5 ; sélecteur de fichiers d'un Flatpak

### Airi

- [ ] **[T]** Reprise de ses vraies données et usage dans la session
- [ ] **[T]** Démarrage à la demande après installation
- [ ] **[T]** Page Airi des Réglages et rappels
- [ ] **[T]** Relire ses phrases à l'usage et les ajuster

### Qualité

- [ ] **[T]** Accessibilité : essai réel avec Orca
- [ ] **[T]** Mesurer la mémoire et le démarrage du bureau complet
- [ ] **[T]** Autre matériel : essayer Nashi sur une troisième machine
- [ ] **[T]** Interfaces des applications : les parcourir une à une dans la
      vraie session (Calme dans chaque app)

## Décisions

- **Composants conservés** : KWin, KDE Frameworks, KScreenLocker, PowerDevil,
  libkscreen et l'agent polkit. Les réécrire coûterait très cher ; certains
  peuvent tirer des paquets Plasma. Les dépendances sont dans
  [DEPENDANCES.md](DEPENDANCES.md).
- **Configuration partagée avec Plasma** (énergie, écrans, verrouillage) :
  assumée. La séparer demanderait un `XDG_CONFIG_HOME` propre à Nashi, que
  subiraient aussi les applications tierces (`session/README.md`).
- **Nashi DE reste installable sur une Arch ordinaire**, Nashi OS vient par-dessus.
- **Surfaces, pas apps** (2026-12-15) : Lieux, le Lecteur et l'Atelier ne
  fusionnent pas ; ils deviennent des surfaces que la ligne fait apparaître.
- **Airi est la mascotte et l'IA de Nashi** (Vision 4, bureau en orbite) ;
  Core est son moteur d'actions.
