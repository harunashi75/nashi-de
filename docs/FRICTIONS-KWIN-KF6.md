# Points de friction avec KWin et KDE Frameworks 6

Nashi n'est pas Plasma, mais il s'appuie sur KWin (compositeur),
KScreenLocker, kglobalacceld et une partie de KDE Frameworks 6. Cette page
liste ce qui, chez eux, peut changer sous nos pieds : les interfaces
utilisées sans promesse de stabilité, et ce que l'utilisateur verrait si
elles cassaient. À relire après chaque nouvelle version de Plasma (tous les
quatre mois environ) et quand une mise à jour d'Arch casse quelque chose.

Établie le 2026-12-19 à partir du code. La liste des paquets est dans
[DEPENDANCES.md](../DEPENDANCES.md) ; cette page ne la répète pas.

## Versions essayées

Versions installées sur le PC principal, où la session Nashi tourne chaque
jour (2026-12-19) :

| Paquet | Version |
|---|---|
| `kwin`, `kscreenlocker`, `kglobalacceld`, `libkscreen`, `layer-shell-qt`, `powerdevil` | 6.8.4 |
| KDE Frameworks (`kconfig`, `kio`, `kidletime`…) | 6.33.0 |
| `qt6-base` | 6.12.1 |
| API des effets KWin (`KWIN_EFFECT_API_VERSION`) | 0.237 |

Rien n'a été essayé sur une version plus ancienne. Nashi suit Arch : on vise
la version du jour, pas les anciennes.

## Les niveaux de risque

- **Rouge** : API sans aucune stabilité promise. Casse sans prévenir, parfois
  à chaque version.
- **Orange** : interface interne de KDE (D-Bus, format d'un fichier de
  config, API QML de KWin). Elle tient d'une version à l'autre en pratique,
  mais KDE peut la changer sans dépréciation.
- **Vert** : bibliothèque ou interface publique (KF6, protocoles Wayland,
  freedesktop). Une rupture serait annoncée et passerait par KF7.

## Rouge

### 1. L'effet C++ `nashi-corners`

[kwin/effects/nashi-corners/](../kwin/effects/nashi-corners/) arrondit les
coins des applications tierces sans décoration, et entoure la fenêtre active
à l'accent.

- **Ce qu'il utilise** : les en-têtes internes de KWin (`effect/effect.h`,
  `effect/effectwindow.h`, `window.h`, `scene/borderradius.h`,
  `scene/outlinedborderitem.h`, `scene/windowitem.h`), dont
  `Window::setBorderRadius()`, `Window::borderRadiusChanged` et
  `EffectWindow::window()`. KWin le dit lui-même dans `effect.h` : *« This
  API is not providing binary compatibility and thus the effect plugin must
  be compiled against the same kwin version »*.
- **Ce qui casse** :
  - à **chaque** version de KWin, même une corrective : l'identifiant du
    plugin contient la version exacte. Compilé pour une autre version, l'effet
    n'est pas chargé. Les coins redeviennent carrés et le contour
    disparaît, sans aucune erreur visible.
  - de temps en temps, la **compilation** : une classe renommée, ou
    `setBorderRadius` remplacé (c'est une API récente, faite pour les
    décorations).
- **Garde-fou** : [packaging/built-against.sh](../packaging/built-against.sh)
  donne la version exacte de `kwin`, et la CI recompile dès qu'elle change
  (à valider au premier tour réel, R19 dans [ROADMAP.md](../ROADMAP.md)). CMake saute l'effet si les
  en-têtes de KWin manquent.
- **Repli** : aucun. Les fenêtres restent utilisables, seuls les coins
  et le contour changent.

### 2. La fermeture des fenêtres à la déconnexion

[src/controls/powercontrol.cpp](../src/controls/powercontrol.cpp) appelle
`org.kde.KWin.Session.closeWaylandWindows` sur `/Session` avant de fermer la
session, d'éteindre ou de redémarrer.

- C'est l'appel que ksmserver fait pour Plasma, pas une interface pour des
  tiers. KWin peut le renommer, ou le réserver à ksmserver.
- **Ce qui casse** : « éteindre », « redémarrer » et « fermer la session »
  échouent avec le message « La session reste ouverte ». Il faudrait alors
  fermer les fenêtres soi-même (protocole `xdg_toplevel.close`).

### 3. `setForeignShortcutKeys` de kglobalacceld

[src/services/shortcutmanager.cpp](../src/services/shortcutmanager.cpp)
donne Meta+Q, Meta+↑, Meta+Entrée… à KWin et au shell en réécrivant les
touches d'actions qui ne sont pas les siennes (`setForeignShortcutKeys`,
`getComponent`, `allShortcutInfos`, `globalShortcutsByKey`).

- Interface D-Bus de kglobalacceld, faite pour le module de Réglages de
  Plasma, sans documentation publique.
- **Ce qui casse** : les raccourcis de Nashi par défaut ne sont pas posés,
  et ceux de KWin restent sur ces touches.

## Orange

### 4. Le script `nashi-bridge`, le cœur du lien avec les fenêtres

[kwin/nashi-bridge/contents/code/main.js](../kwin/nashi-bridge/contents/code/main.js)
est chargé par le shell (`org.kde.kwin.Scripting`, `loadScript` puis
`start`). Il envoie la liste des fenêtres au shell et exécute ses commandes.

- **API JavaScript de KWin utilisée** : `workspace.stackingOrder`,
  `windowAdded`, `windowRemoved`, `windowActivated`, `activeWindow`,
  `currentDesktop`, `desktops`, `activeScreen`, `clientArea(KWin.MaximizeArea)`,
  `callDBus`. Par fenêtre : `internalId`, `desktopFileName`, `resourceClass`,
  `caption`, `pid`, `frameGeometry`, `clientGeometry`, `minSize`, `output`,
  `minimized`, `fullScreen`, `maximizeMode`, `setMaximize()`, `noBorder`,
  `tile`, `dock`, `deleted`, `move`, `resize`, `closeWindow()`, et leurs
  signaux `…Changed`.
- C'est l'API publique des scripts, mais elle suit le code interne de KWin.
  Elle a déjà beaucoup changé entre Plasma 5 et 6 (`clientList` devenu
  `stackingOrder`, `client` devenu `window`, `desktop` devenu `desktops`).
- **Astuce fragile** : un script KWin ne peut pas recevoir d'appels D-Bus.
  Il demande donc les commandes au shell par un appel qui reste en attente
  (`pollCommands`, réponse vide au bout de 20 s). Si `callDBus` change de
  comportement (délai d'attente, appels en parallèle), le pont se fige.
- **Ce qui casse** : presque tout ce qui touche aux fenêtres. Le journal
  et « mes surfaces » vides, Nashi Spatial (placement, hibernation), la
  barre qui ne reprend pas le clavier, « réduis », « ferme ». C'est le point
  le plus large de cette page.
- **À vérifier** : `tst_windowbridge` teste le format des messages, pas KWin.
  Sur une vraie session, `tools/test/check-session.sh`.

### 5. Les autres paquets KWin de Nashi

| Paquet | API | Ce qui casse |
|---|---|---|
| [nashi-morph](../kwin/effects/nashi-morph/) (effet JS) | `effects.windowAdded`, `windowFrameGeometryChanged`, `animate()`, `Effect.Size`, `Effect.Translation`, `animationTime()` | les surfaces de Spatial sautent au lieu de glisser |
| [nashi-gestures](../kwin/scripts/nashi-gestures/) (script QML) | `org.kde.kwin` : `SwipeGestureHandler`, `PinchGestureHandler`, `DBusCall`, `KWin.readConfig`, `Workspace.slot…` | gestes à 3 et 4 doigts sans effet |
| [tabbox/nashi](../kwin/tabbox/nashi/) (Alt+Tab) | `org.kde.kwin` : `TabBoxSwitcher`, son modèle, `screenGeometry`, `WindowThumbnail` | KWin retombe sur un sélecteur de secours |

Les gestes appellent aussi des raccourcis de KWin par leur nom :
`Overview`, `Grid View`, `Expose` (de même `Overview` dans
[src/applauncher.cpp](../src/applauncher.cpp)). Un nom changé et le geste
ne fait plus rien.

### 6. L'écran de verrouillage, déguisé en « shell Plasma »

KScreenLocker cherche son écran dans le paquet du shell Plasma nommé par
`PLASMA_DEFAULT_SHELL` (posé par
[session/startnashi.in](../session/startnashi.in)) : Nashi installe un faux
shell, [data/lockscreen/org.nashi.shell/](../data/lockscreen/org.nashi.shell/),
qui ne contient que `contents/lockscreen/LockScreen.qml`.

- **Contrat avec le greeter** (non documenté, lu dans le code de
  KScreenLocker) : les propriétés `notification` et `viewVisible`, les
  signaux `clearPassword()` et `notificationRepeated()`, et le contexte
  `authenticator` (`startAuthenticating()`, `respond()`, `promptForSecret`,
  `unlocked`), `config`, `kscreenlocker_userName`, `kscreenlocker_userImage`.
- **Ce qui casse** : si KScreenLocker change ce contrat ou cesse de lire
  `PLASMA_DEFAULT_SHELL`, il montre son écran de secours.
  On peut toujours déverrouiller, mais ce n'est plus Nashi.
- **À terme** : Nashi Login Manager pourrait verrouiller lui-même (R39).

### 7. Les interfaces D-Bus de KWin et de KDE

| Interface | Où | Ce qui casse |
|---|---|---|
| `org.kde.KWin` `/KWin` : `reconfigure`, `showDesktop`, `activeOutputName` | Réglages, thème de décoration, lanceur, ordre des écrans | un réglage de fenêtre attend la prochaine session ; « montre le bureau » ; l'écran de la barre |
| `org.kde.kwin.Effects` `/Effects` : `loadEffect`, `unloadEffect` | shell (nashi-morph), Réglages › Fenêtres | animations qui ne s'activent pas |
| `org.kde.kwin.Scripting` `/Scripting` : `loadScript`, `unloadScript`, `start` | [src/services/kwinbridge.cpp](../src/services/kwinbridge.cpp) | le pont (point 4) n'est pas chargé |
| `org.kde.KWin.VirtualDesktopManager` | [src/controls/workspacecontrol.cpp](../src/controls/workspacecontrol.cpp) | activités, bureaux |
| `org.kde.KWin.InputDevice`, `InputDeviceManager` | Réglages › Clavier et souris | pavé tactile, souris |
| `org.kde.KWin.NightLight` | Réglages › Affichage, Pulse | veilleuse |
| `org.kde.KWin.ScreenShot2` (accès réservé par `X-KDE-DBUS-Restricted-Interfaces` dans le `.desktop`) | [apps/shot/kwincapture.cpp](../apps/shot/kwincapture.cpp) | Nashi Shot ne capture plus |
| `org.kde.KWin.BlendChanges` | [kit/colorscheme.cpp](../kit/colorscheme.cpp) | passage clair/sombre sans fondu |
| `org.kde.KGlobalSettings.notifyChange` | [kit/colorscheme.cpp](../kit/colorscheme.cpp) | les applications KDE ouvertes ne changent de couleurs qu'à leur relance |
| `org.kde.kglobalaccel.Component.invokeShortcut` | gestes, lanceur | voir point 5 |
| `org.kde.Solid.PowerManagement`, `org.kde.ScreenBrightness` (PowerDevil) | énergie, luminosité | repli de Nashi : logind et `/sys/class/backlight` |
| `org.kde.screensaver` (`configure`) | Réglages › Verrouillage | aperçu du réglage |

### 8. Les fichiers de config de KDE, lus et écrits directement

Nashi écrit dans les fichiers de KDE par KConfig, au lieu de passer par les
modules de Réglages de Plasma (qu'il n'embarque pas). Le format de ces
fichiers n'est pas une API : une clé renommée et le réglage est ignoré sans
erreur.

| Fichier | Clés utilisées | Par |
|---|---|---|
| `kwinrc` | `[TabBox]`, `[Plugins]` (`nashi-gesturesEnabled`, `nashi-cornersEnabled`, effets), `[Windows]` (bords, coins actifs), `[NightColor]`, `[Desktops]`, `[Script-nashi-gestures]`, décoration | Réglages, thème, [data/themes/session/kwinrc.in](../data/themes/session/kwinrc.in) |
| `kwinrulesrc` | règles par application (`[General]`, groupes numérotés) | Réglages › Fenêtres |
| `knighttimerc` | heures de la veilleuse | Réglages › Affichage |
| `kglobalshortcutsrc` | lu seulement (format « actuelles,par défaut,nom ») | Réglages › Raccourcis |
| `kscreenlockerrc` | délai, fond d'écran (`org.kde.image`) | Réglages › Verrouillage |
| `kxkbrc` | dispositions du clavier | Réglages › Clavier |
| `powerdevilrc` | veille, extinction de l'écran, profils | Réglages › Énergie et le repli sans PowerDevil ([src/services/powerfallback.cpp](../src/services/powerfallback.cpp)) |
| `kdeglobals` | schéma de couleurs | [kit/thememanager.cpp](../kit/thememanager.cpp) |

Le plus exposé est `powerdevilrc` : sans PowerDevil, Nashi applique lui-même
ces réglages. Si PowerDevil change son format, la version complète et la
version légère n'obéissent plus aux mêmes clés.

## Vert

Utilisé par l'API publique, rien de particulier à surveiller hors d'un
passage à KF7 ou Qt 7 :

- KDE Frameworks : KConfig, KCoreAddons, KService, KIO, KGlobalAccel
  (côté client), KGuiAddons, KIdleTime, KCalendarCore, Solid, libkscreen
  (`KF6::Screen`, `KF6::ScreenDpms`).
- `layer-shell-qt` (protocole `wlr-layer-shell`) pour la ligne, le bord du
  haut, l'écran de repos.
- Le thème de décoration Aurorae ([data/themes/decoration/](../data/themes/decoration/)) :
  un format ancien et stable.
- Les interfaces freedesktop : logind, `locale1`, `timedate1`,
  StatusNotifierItem, portails.

Une exception à garder en tête : `qt6-base` change le format des fichiers
QML précompilés à chaque version mineure, d'où la recompilation dans
`built-against.sh`. C'est Qt, pas KDE.

## Après une nouvelle version de Plasma

1. Recompiler (la CI le fait d'après `built-against.sh`). Une erreur dans
   `kwin/effects/nashi-corners` = point 1.
2. Lancer `ctest` puis, dans la session, `tools/test/check-session.sh`.
3. Vérifier à la main ce que les tests ne voient pas :
   - une fenêtre tierce sans barre a les coins ronds (point 1) ;
   - le journal liste les fenêtres, « réduis » et « ferme » marchent, Spatial
     place une fenêtre (point 4) ;
   - Alt+Tab montre la fenêtre choisie en grand et les tuiles à droite, un geste à 3 doigts ouvre la ligne
     (point 5) ;
   - verrouiller montre Airi qui dort, et le mot de passe déverrouille
     (point 6) ;
   - « fermer la session » ferme bien la session (point 2).
4. Lire les notes de version de KWin pour les mots `scripting`, `effect`,
   `tabbox`, `KScreenLocker`, `kglobalaccel`.
5. Mettre à jour le tableau « Versions essayées » ci-dessus.
