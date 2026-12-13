# Ce qu'était Nashi avant Calme

Ce dossier garde ce que le bureau Calme a remplacé, pour qui veut voir ce
qu'était Nashi avant. Rien ici n'est compilé ni installé.

Retiré le 2026-12-12, avec le passage au bureau Calme (étape 1 : le shell) :

| Ici | Ce que c'était | Ce qui le remplace |
|---|---|---|
| `ui/Dock*.qml`, `ui/Launcher*.qml`, `ui/launcher/` | Le dock et le lanceur | La ligne d'intention (« apps ») |
| `ui/TopWindow.qml`, `ui/panel/`, `ui/PanelToolTip.qml` | Le panneau du haut et sa zone de notification | Le bord du haut, qui se révèle au pointeur ; « arrière-plan » dans la ligne |
| `ui/PulsePanel.qml`, `ui/StatusPanelWindow.qml`, `ui/*Panel.qml`, `ui/TrayPopupWindow.qml` | Pulse et les panneaux rapides | Des demandes et un contrôle éphémère |
| `ui/home/`, `ui/DesktopBackground.qml`, `ui/wallpaper/`, `ui/ScreenDesktop.qml` | Le bureau en orbite et Nashi Flow | L'écran de repos : l'heure, la date, une ligne |
| `ui/Airi*.qml` | Le robot Airi et sa bulle | La lumière d'Airi dans la ligne |
| `ui/notifications/`, `ui/PopupsWindow.qml`, `ui/ToastWindow.qml` | Les bulles de notification | Airi se réchauffe ; « notifications » dans la ligne |
| `ui/HardwareOsdWindow.qml` | L'horizon du volume et de la luminosité | Le contrôle éphémère |
| `ui/DesktopMenuWindow.qml`, `ui/WindowPicker.qml`, `ui/picker/`, `ui/OverviewPanel.qml`, `ui/ShellButton.qml` | Le menu-constellation, le choix de fenêtres du dock, la vue d'ensemble | Rien : Alt+Tab et la ligne suffisent |
| `src/autospaces.*`, `tests/tst_autospaces.cpp` | Les espaces automatiques | Les activités (« nouvelle activité », « range », « reprends ») |

Puis, le même jour, les écrans autour du bureau sont passés en Calme
(maquette `design/calme/ecrans.html`) :

| Ici | Ce que c'était | Ce qui le remplace |
|---|---|---|
| `greeter/` | La connexion : comptes en planètes, sessions en lunes, étoiles du mot de passe | Airi, un salut, la ligne du mot de passe ; compte, session, réseau, accessibilité et alimentation dans les coins |
| `lockscreen/` | Le verrouillage dans le même univers | Airi endormie au-dessus de l'heure, « Pendant ton absence », la ligne au réveil |
| `splash/` | Le chargement : l'hyperespace et l'orbite du bureau | Airi sourit puis descend devenir la lumière de la ligne |
| `plymouth/` | Le démarrage : big bang, constellation, trou noir à l'arrêt | Airi s'éveille dans un anneau fin ; « À bientôt. » à l'arrêt |
| `settings/Welcome.qml`, `settings/WallpaperSection.qml` | L'accueil en cinq étapes (fond, dock ou barre…) | Quatre phrases d'Airi : jour ou nuit, sa couleur, la ligne |

Puis l'interface éphémère est devenue générée (maquette
`design/calme/ephemere.html`) :

| Ici | Ce que c'était | Ce qui le remplace |
|---|---|---|
| `ui/EphemeralWindow.qml` | Le contrôle de l'étape 1, écrit à la main pour le volume, la lumière et le micro | Le même contrôle, dessiné depuis ce que chaque capacité de Nashi Core déclare (niveau, interrupteur, choix, liste) |
| les lignes « son », « bluetooth », « apparence »… de la barre (`src/core/settingscapabilities.cpp`) | Une liste de lignes par réglage | Une ligne qui ouvre le contrôle éphémère |

L'historique de chaque fichier reste lisible avec `git log --follow old/<chemin>`.

Le 2026-12-13, les applications sont passées en Calme (maquette
`design/calme/apps.html`), étape 1 : le fond commun.

| Ici | Ce que c'était | Ce qui le remplace |
|---|---|---|
| `apps/*/qml/OrbitView.qml` | La scène Orbite de chaque app (lunes, bulles, trous noirs) et son bouton « Vue classique » | La vue d'origine de l'app, repeinte en papier et encre |
| `apps/settings/qml/Orbit*.qml` | L'accueil des Réglages en astres et constellations | La liste de tous les réglages, avec sa recherche |
| `kit/NSky.qml`, `NScene`, `NOrb`, `NHold`, `NHole`, `NAstre`, `NHalo`, `NNight`, `NPowerHole`, `NPasswordOrbit`, `NWallpaper`, `NViewButton` | Le ciel étoilé derrière chaque fenêtre et les briques d'Orbite | Une fenêtre de papier : le titre seul, centré ; « réduire · agrandir · fermer » au survol |

Étape 3 : trois applications disparaissent dans la ligne.

| Ici | Ce que c'était | Ce qui le remplace |
|---|---|---|
| `apps/calculator/` | Nashi Calculator, son clavier et son historique | La ligne calcule (« 12 × 4,5 », Entrée copie) |
| `apps/monitor/` (sauf la lecture de /proc, restée dans `apps/monitor`) | Nashi Monitor : graphiques, détails, liste des processus | « cpu », « mémoire », « la machine » : un contrôle éphémère, le plus gourmand et « ferme » |
| `tests/tst_calculator.cpp` | Les tests de la calculatrice | Ceux du calcul de la ligne (`tst_launchersearch`) |

Nashi Shot reste, mais n'est plus une application (`NoDisplay`) : la ligne
et les touches Impr l'appellent sans fenêtre, l'image est copiée et gardée
dans Images.

Étape 4 : PDF, Photos et Média deviennent une seule application, le Lecteur
(`apps/reader`, `nashi-reader`). Leur cœur (dossiers, impression, sous-titres,
MPRIS, fenêtres) y a déménagé ; seules leurs coquilles restent ici.

| Ici | Ce que c'était | Ce qui le remplace |
|---|---|---|
| `apps/pdf/` (`main.cpp`, `.desktop`, icône) | Nashi PDF, son lanceur et son icône | Le Lecteur ouvre la page dans sa fenêtre |
| `apps/photos/` (`main.cpp`, `.desktop`, icône) | Nashi Photos, son lanceur et son icône | Le Lecteur ouvre l'image dans sa fenêtre |
| `apps/media/` (`main.cpp`, `.desktop`, icône) | Nashi Media, son lanceur et son icône | Le Lecteur ouvre le film ; les suivants rejoignent la même lecture |

Étape 5 : Fichiers, Archives, Disques et Clé USB deviennent une seule
application, Lieux (`apps/places`, `nashi-places`). Leurs cœurs restent des
bibliothèques : `apps/archive` (libarchive), `apps/disks` (UDisks, aussi pour
le shell) et `apps/usb` (écriture d'image).

| Ici | Ce que c'était | Ce qui le remplace |
|---|---|---|
| `apps/files/` (`main.cpp`, `.desktop`, icône, `Main`, `FolderPane`, `Toolbar`, `PlaceList`, `StatusBar` et ses menus) | Nashi Files : volets côte à côte, grille, miniatures, barre d'outils et barre latérale | Une liste de rangées en Calme ; « ouvre à côté » ouvre une autre fenêtre ; Ctrl+L et « menu » pour le reste |
| `apps/archive/` (`main.cpp`, `.desktop`, icône, `qml/`) | Nashi Archive, sa fenêtre de parcours et celle de création | On entre dans une archive comme dans un dossier ; « compresse » et « extrais ici » se font sous la rangée |
| `apps/disks/` (`main.cpp`, `.desktop`, icône, `Main`, `DriveList`) | Disques, avec sa liste de disques | Les disques sont des lieux ; « partitions… » ouvre la vue d'un disque dans Lieux |
| `apps/usb/` (`main.cpp`, `.desktop`, icône, `Main`, `ConfirmDialog`) | Clé USB | « grave une image » et « formate » sur une clé, ou « grave sur une clé » sur une ISO |

Étape 6 : les apps qui restent sont repeintes en Calme (Web, Éditeur, Notes,
Torrent, Calendrier, Terminal, Réglages). Seuls les Réglages laissent quelque
chose ici.

| Ici | Ce que c'était | Ce qui le remplace |
|---|---|---|
| `apps/settings/qml/Constellation.qml`, `NavItem.qml` | L'accueil des Réglages en constellations : une étoile ronde par page, reliées par des traits | Une rangée par page : son nom, ce qu'on y règle en pâle ; taper filtre |

Puis Nashi Aura a remplacé ce qui restait de Nashi Flow (maquette
`design/calme/aura.html`) :

| Ici | Ce que c'était | Ce qui le remplace |
|---|---|---|
| `src/starfield.*`, `tests/tst_starfield.cpp` | Les étoiles de Nashi Flow, encore compilées sans être affichées | Nashi Aura (`src/aura.*`) : une lumière qui respire au fond de l'écran de repos |

Puis le logo est passé en Calme : « le mot » (maquette `design/calme/aura.html`).

| Ici | Ce que c'était | Ce qui le remplace |
|---|---|---|
| `kit/nashi-logo.svg` | Le fruit d'un seul trait sur un disque violet sombre, en dégradé | `kit/NLogo.qml` : « nashi » en lettres fines, le point du i est la lumière d'Airi, à la couleur d'accent |
