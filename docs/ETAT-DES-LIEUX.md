# État des lieux de Nashi OS

Aide-mémoire du projet, établi le **2026-12-19** (version 0.3.0 + « Unreleased »).
Photo à un instant donné : ce qui reste à construire vit dans
[ROADMAP.md](../ROADMAP.md) (la liste complète, points numérotés),
ce qui est fait dans le [CHANGELOG](../CHANGELOG.md).

## 1. En un coup d'œil

| | |
|---|---|
| Version | 0.3.0, avec une grosse section « Unreleased » dans le CHANGELOG |
| Historique | 370 commits en 3 semaines (26 nov → 18 déc), 67 le seul 6 déc |
| Code (C++/QML) | environ 99 500 lignes, dont 12 300 de tests |
| Branche | `main` seule, arbre propre, 1 commit non poussé (au 19 déc.) |
| Tests | 69 sur 69 passent (le 19 déc., après recompilation ; `appcontrols` échouait sur un `build/` périmé) |
| Traductions | EN **incomplètes** : ≈ 180 chaînes en retard (vu le 19 déc. avec `update_translations`, voir B5.12) |

## 2. Structure du projet

| Dossier | Rôle | Taille du code |
|---|---|---|
| `src/` | Processus `nashi-desktop` : shell Calme, Core, Spatial, pont KWin, services | 21 400 lignes |
| `src/core/` | Nashi Core : capacités, permissions, journal, activités, mémoire, objets | dans `src/` |
| `ui/` | QML de Calme : la ligne (`AskBar`), contrôles éphémères, écran de repos | 3 700 lignes |
| `kit/` | NashiKit : thème, composants `N*.qml`, openfiles, positions, aura, gtktheme | 6 400 lignes |
| `style/` | Plugin de style Qt, pour que les apps tierces ressemblent à Calme | 1 000 lignes |
| `kwin/` | Script pont, effets `nashi-morph` et `nashi-corners` (C++), tabbox, gestes | 830 lignes |
| `session/` | `startnashi`, superviseur, entrée Wayland, login greetd | 200 lignes |
| `apps/` | 19 dossiers (détail ci-dessous) | environ 52 000 lignes |
| `data/` | Thèmes (icônes, curseur, GTK, décoration), Plymouth, schémas de couleurs, menus, écran de verrouillage | 28 Mo |
| `packaging/` | PKGBUILD, ISO archiso, trousseau de clés, scripts de build | |
| `tests/` | 69 tests (Qt Test), dont un test QML pour la ligne | |
| `design/` | Maquettes HTML, logos, PDF du plan Spatial : **local seulement**, ignoré par git | 1,9 Mo |
| `docs/` | Captures d'écran et ce document | |

**Les apps, par taille :**

- **Gros :** Settings (13 800 lignes), Places (7 000), Reader (6 300).
- **Moyens :** Atelier (3 700), Terminal (3 400), Editor (3 300), Airi (2 800), Install (1 900).
- **Petits :** Monitor, Calendar, Greeter, Web, Torrent, Shot, Archive, Notes, Disks, USB, Splash.

`archive`, `disks`, `usb` et `monitor` sont des bibliothèques pour Places et la
ligne, pas des applications.

## 3. Ce qui est fait

- **Architecture « Airi comprend, Core exécute, Calme présente »** : Core complet
  (capacités, permissions, journal avec annulation, mémoire 90 jours, « ceci »,
  D-Bus `org.nashi.Core`) ; moteur d'intentions d'Airi sans modèle de langage
  (163 règles FR, 153 EN).
- **Activités** à la place des espaces de travail : fichiers, dossiers, pages web,
  places de fenêtres.
- **Interface éphémère** déclarée par les apps (`AppControls`), page
  Réglages › Mémoire, lecture de `recently-used.xbel`.
- **Nashi Spatial** phases 1 à 3, activé par défaut.
- **Apps réécrites sans KDE** : Terminal (libvterm), Editor, Places, Reader,
  Atelier (pages `.odt`, tableaux `.ods`).
- **Calme** : la ligne, l'écran de repos, les contrôles générés, Airi en lumière.
- **Thème** Qt, GTK 3/4, Firefox ; coins arrondis des apps tierces (`nashi-corners`).
- **Connexion** (greetd), **verrouillage**, **splash Plymouth**, **installateur**,
  **ISO live** : testés sur le portable et le PC principal.
- **Paquets signés**, dépôt `[nashi]` publié par la CI, qui recompile quand
  KWin ou Qt changent côté Arch.

## 4. Ce qui reste à faire

**Fiabilité**
- Nashi Spatial phase 4 : hibernation et restauration des activités (le plus gros morceau).
- Découper les gros fichiers : `apps/places/qml/Main.qml` (1 571 lignes),
  `systemcapabilities.cpp` (1 134), `AskBar.qml` (1 088) ; aussi
  `terminalwindow.cpp` (1 077) et `FilmWindow.qml` (1 053).
- Écrire la page « points de friction KWin / KF6 » (risque structurel).

**Installation et système**
- Double démarrage dans l'installateur.
- Installation `minimal`, sans `plasma-workspace`.
- « Changer d'utilisateur » (greetd ne sait pas ouvrir une seconde session).

**Calme : dissoudre les apps** (3 étapes, aucune faite)
1. Retirer Lieux, Lecteur et Atelier du lanceur.
2. Verbes de Lieux déclarés à Core.
3. Verbes du Lecteur (PDF, film, image).

**Apps** : Agenda CalDAV ; décider si les notes entrent dans l'Atelier.

**Airi** : voix locale (phase 4), validation (phase 5), `llama.cpp` facultatif
(phase 6), comprendre une phrase libre, proposer au bon moment.

**Plus tard** : la voix, puis la continuité entre appareils.

**Essais sur machine** : une vingtaine de cases `[T]` dans la ROADMAP (Atelier,
Core étapes 4 et 5, installation `minimal`, extinction, OBS, XWayland, Airi,
Orca, mesures, troisième machine).

## 5. Ménage et obsolète

**Bon état**
- Aucun code mort détecté : tout `.cpp` et `.qml` est référencé, chaque
  composant `N*.qml` et chaque icône du kit est utilisé.
- Aucun TODO ni FIXME. Pas de `.bak` ni `.orig`. Une seule branche.
- L'ancien dossier `old/` n'est plus dans l'arbre, seulement dans l'historique git.

**À nettoyer ou vérifier**
1. `packaging/out/` : 1,8 Go, vieille ISO du 12 décembre (avant Calme, Aura, Atelier, corners). Obsolète.
2. `build/` : 942 Mo, ignoré par git, probablement en partie périmé.
3. `design/` : plusieurs générations de maquettes (Flow v1.3, Vision 4, Réglages Orbite, `orbite/`, `calme/`, `calme-horizon/`). Seul `calme` est la direction adoptée.
4. `session/README.md` : vocabulaire « lanceur de session » / clé `launcher` (KDE), à vérifier.
5. `tools/test/` : 2 scripts (`check-session.sh`, `install-arch.sh`) non documentés.
6. `PKGBUILD` : `pkgver=0.3.0.r0.g0000000` est un marqueur calculé par `pkgver()`, normal.

## 6. Incohérences à trancher

- **Test `appcontrols` en échec** (`tests/tst_appcontrols.cpp` lignes 48 et 82 :
  0 entrée au lieu d'au moins 1, puis 2 au lieu de 1). Peut venir d'un `build/`
  périmé ou du D-Bus de test ; pas vérifié. La fonction est cochée « faite ».
- **Cases cochées mais pas essayées** : interface éphémère, mémoire, activités
  sans Spatial, CI qui recompile après une mise à jour d'Arch.
- **Installation `minimal`** : à essayer (ROADMAP) et à préparer (AMELIORATIONS).
- **Phases d'Airi** : les 4, 5 et 6 sont citées, les 1 à 3 ne sont décrites nulle part.
- **Surfaces sans lanceur** : ARCHITECTURE dit « being finished », l'étape 1 n'est pas faite.

## 7. Risques structurels

- Dépendance à KWin et KF6 : API non publiques, recompilation à chaque mise à jour de KWin.
- Settings monolithique (13 800 lignes).
- Core tourne dans `nashi-desktop` : si le shell tombe, Core aussi.
- Une seule personne, deux machines de test.
- Configuration partagée avec Plasma (énergie, écrans, verrouillage), assumée.

## 8. Plan proposé

1. Remettre les docs à plat (ROADMAP / AMELIORATIONS, dates, langues).
2. Trancher le test `appcontrols` : recompiler `build/` puis relancer.
3. Passe d'essais sur le portable (les `[T]`).
4. Libérer 1,8 Go (vieille ISO), en générer une neuve.
5. Construire : Spatial phase 4, découpage des gros fichiers, puis « dissoudre les apps ».

## 9. Convention des langues des documents

- **Anglais** (public, vitrine) : README, ARCHITECTURE, CHANGELOG, SECURITY.
- **Français** (travail du mainteneur) : ROADMAP, AMELIORATIONS, DEPENDANCES,
  session/README, CI, ce document.
