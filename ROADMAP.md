# Feuille de route Nashi DE

Objectif : un environnement de bureau basé sur Qt 6, KDE Frameworks 6 et KWin,
qui s'installe et fonctionne **sans le bureau Plasma**.

## Comment suivre

- `[ ]` à faire, `[x]` fait ou vérifié.
- Repères : **[C]** constaté dans le code ou les journaux, **[T]** à tester
  (peut-être déjà fonctionnel), **[+]** amélioration ou ajout.
- Quand une ligne est cochée, ajouter la date et le commit ou le résultat du
  test, par exemple : `— fait le 2026-12-05 (abc1234)`.
- Un test qui échoue reste décoché, avec une note sur ce qui a été observé.

Liste établie le 2026-12-03 (commit `3f30c99`), à partir d'une lecture partielle
du code, de la compilation, des tests (8 suites réussies) et des journaux.

## Par où commencer

Mise à jour le 2026-12-08.

1. ISO reconstruite sur le portable : session live, installation avec et sans
   connexion automatique, déconnexion, ajout de `[nashi]`.
2. Réglages › Démarrage avec le vrai `pkexec`.
3. KWallet à la connexion avec Nashi Login Manager (écrit, à essayer).
4. Une semaine d'usage réel, en notant chaque retour dans le journal.
5. Essais matériels restants : hibernation, écran branché à chaud,
   Bluetooth, imprimante, Disques et USB sur un vrai support.
6. Signer les paquets avant de proposer Nashi à d'autres personnes.

## Phase 1 : utilisable tous les jours

### Fichiers

- [x] **[C]** Monter, démonter et éjecter les clés USB et disques
      — fait le 2026-12-03 (test avec deux volumes USB simulés et un volume
      occupé, essai sur matériel réel à faire)
- [x] **[+]** Montage automatique en option — fait le 2026-12-03
      (réglage et branchement simulés, essai sur matériel réel à faire)
- [x] **[C]** Dialogue de conflit : remplacer, renommer, ignorer, appliquer à tous
      — fait le 2026-12-03 (tests KIO sur deux conflits par transfert) ;
      boîte Nashi à la place de celle de KDE le 2026-12-05 (conflits et
      erreurs « ignorer, réessayer », nom choisi, aucune fenêtre KDE ouverte
      dans `tst_fileactions` ; vue hors écran)
- [x] **[C]** Extraire et compresser des archives
      — fait le 2026-12-03 (archive tar.gz créée et extraite avec Ark)
- [x] **[+]** Annuler (Ctrl+Z) — fait le 2026-12-03
      (copie, déplacement, renommage et corbeille vérifiés)
- [x] **[+]** Suppression définitive (Maj+Suppr)
      — fait le 2026-12-03 (raccourci, annulation et confirmation testés)
- [x] **[+]** Plusieurs transferts à la fois — fait le 2026-12-03
      (deux transferts indépendants, annulation individuelle)
- [x] **[+]** Partages réseau (SMB, SFTP) — fait le 2026-12-03
      (navigation et copies bidirectionnelles sur des serveurs de test locaux)
- [x] **[+]** Tests des copies, déplacements et suppressions
      — fait le 2026-12-03 (9 suites CTest réussies, dont `fileactions`)

### Session et robustesse

- [x] **[C]** Relancer le shell après un plantage sans terminer la session ni
      fermer les applications — fait le 2026-12-03 (KWin et le client Wayland
      gardent leur PID après un `SIGKILL` du shell, démarrage XDG exécuté une fois)
- [x] **[T]** Verrouillage manuel — vérifié le 2026-12-03
      (activation de KScreenLocker dans KWin virtuel)
- [x] **[T]** Verrouillage automatique et avant la veille
      — inactivité et verrouillage sur le signal de veille vérifiés le
      2026-12-03 avec KWin virtuel et logind simulé. Validé à l'usage sur le
      portable le 2026-12-07.
- [x] **[T]** Veille, réveil, hibernation
      — appels veille et hibernation et signal de reprise vérifiés le
      2026-12-03 avec logind simulé. Validé le 2026-12-10 : une nuit en
      session, deux cycles de veille et réveil. Un défaut trouvé :
      l'écran de verrouillage ne réagissait plus au mot de passe (Entrée
      avant la demande de PAM) ; corrigé le jour même (`tst_lockscreen`),
      à revérifier à l'usage. L'hibernation n'a pas été essayée sur le
      matériel.
- [ ] **[T]** Extinction avec des applications ouvertes
      — fermeture Wayland avant l’appel à logind et abandon sur refus de KWin
      vérifiés le 2026-12-03. Extinction réelle et XWayland à vérifier.
- [ ] **[T]** Branchement et débranchement d'un écran à chaud
      — surfaces recréées avec le même shell lors de la désactivation et
      réactivation d’un écran virtuel le 2026-12-03. Branchement physique à vérifier.

### Matériel et raccourcis

- [x] **[T]** Capture d'écran : zone, fenêtre, écran entier
      — vérifié le 2026-12-04 (trois PNG avec Spectacle dans KWin virtuel).
- [x] **[T]** Nashi Shot : captures et raccourcis après installation
      — fonctionnement confirmé à l’usage le 2026-12-04.
- [x] **[T]** Touches de luminosité et indicateur à l'écran
      — indicateur testé le 2026-12-04 sur un signal PowerDevil simulé.
      Touches validées à l'usage sur le portable le 2026-12-07.
- [x] **[+]** Touches multimédia et lecteur dans le panneau rapide (MPRIS)
      — fait le 2026-12-04 (deux lecteurs de test, raccourcis dans KWin virtuel).
- [x] **[+]** Coupure du micro au clavier, avec indicateur
      — fait le 2026-12-04 (cycle couper/rétablir et affichage dans KWin virtuel,
      serveur audio simulé).
- [ ] **[T]** Appairage Bluetooth avec code (ajouter un agent en cas d'échec)
      — agent ajouté et testé le 2026-12-04 avec BlueZ simulé
      (confirmation, saisie d’un PIN, annulation). Périphérique réel à vérifier.
- [x] **[T]** Wi-Fi, sur une machine qui a une carte
      — testé sur le portable réel (2026-12-07) : liste des réseaux affichée, connexion réussie, tout fonctionne.
- [ ] **[T]** Imprimante réelle
      — aucun service CUPS local ni imprimante de test accessible le 2026-12-04.

### Applications tierces

- [x] **[T]** Partage d'écran en visio et dans OBS
      — le 2026-12-05, xdg-desktop-portal choisit le backend KDE pour
      ScreenCast sous `Nashi:KDE` (journal verbeux, bus privé). Test réel
      dans la session Nashi le 2026-12-05 : **échec** dans Discord. Le portail
      `xdg-desktop-portal` répond « No such interface
      org.freedesktop.impl.portal.ScreenCast » : le backend KDE (démarré à
      06:39:08, une seconde après KWin) n'expose que 10 interfaces (ni
      ScreenCast, ni Screenshot, ni RemoteDesktop, ni GlobalShortcuts), alors
      que le plugin `screencast` de KWin est chargé. Cause (relancer le
      backend n'y change rien) : il n'expose ces interfaces que si
      `XDG_CURRENT_DESKTOP` vaut exactement `KDE`, alors que la session
      utilise `Nashi:KDE` (vérifié sur un bus privé avec le même binaire).
      Correction : surcharge systemd `nashi-portal-kde.conf` (79470a0).
      Confirmé à l'usage le 2026-12-05 : partage d'écran réussi avec Discord.
      OBS pas encore essayé.
- [x] **[T]** Sélecteur de fichiers dans Firefox et les Flatpak
      — le 2026-12-05, backend KDE choisi pour FileChooser ; la session exporte
      `GTK_USE_PORTAL=1`, car Firefox ne voit pas `Nashi:KDE` comme KDE.
      Session Nashi le 2026-12-05 : `GTK_USE_PORTAL=1` présent, portail KDE
      actif. Firefox confirmé à l'usage le 2026-12-05 : Ctrl+O ouvre la boîte
      KDE. Flatpak non installé ici, à essayer le jour où il l'est.
- [ ] **[T]** Trousseau KWallet déverrouillé à la connexion
      — décoché le 2026-12-08 : l'essai ci-dessous datait de Plasma Login
      Manager. Service PAM `nashi-greeter` écrit le 2026-12-08, à essayer sur
      le portable.
      — le 2026-12-05, `pam_kwallet5` est dans le PAM de plasmalogin et
      `pam_kwallet_init` passe par l'autostart Nashi, désormais lancé en
      premier (phase 0). Vérifié le 2026-12-05 dans la session Nashi :
      `PAM_KWALLET5_LOGIN` défini, collection `kdewallet` déverrouillée.
- [x] **[T]** Saisie japonaise avec fcitx5 (messages `kwin_virtualkeyboard` dans
      le journal de session)
      — le 2026-12-05, fcitx5 démarre avec KWin et utilise le protocole Wayland
      natif ; le message du journal est sans gravité. `XMODIFIERS` est
      ajouté pour les applications XWayland. Session Nashi le 2026-12-05 :
      fcitx5 lancé, `XMODIFIERS=@im=fcitx`, Mozc dans le profil. Saisie
      confirmée à l'usage le 2026-12-05 (Ctrl+Espace, conversion en kanji).
      Applications XWayland non essayées séparément.
- [x] **[C]** Changer le raccourci par défaut du lanceur : `Ctrl+Space` est en
      conflit avec fcitx5 — fait le 2026-12-05 (Meta ou Alt+F1 via l'action
      standard de KDE, raccourci personnel facultatif ; `Ctrl+Space` libéré et
      ouverture vérifiés dans KWin virtuel)

## Phase 2 : confort

- [x] **[C]** Multi-écran : fond, barre et dock par écran, choix de l'écran principal
      — fait le 2026-12-05 (écran principal pris dans KScreen et suivi à chaud ;
      panneaux ouverts sur l'écran de la barre cliquée, ou sur l'écran actif
      pour un raccourci ; option « Barre et dock sur tous les écrans » dans
      Réglages › Affichage. Vérifié dans KWin virtuel à deux sorties,
      `tst_screenorder` ; à essayer avec de vrais écrans)
- [x] **[+]** Veilleuse (lumière nocturne de KWin) — fait le 2026-12-05
      (Réglages › Affichage, format de KWin 6.8 : `kwinrc` et `knighttimerc` ;
      relecture par KWin vérifiée dans KWin virtuel, `tst_nightlight` ;
      couleurs réelles à voir dans la session)
- [x] **[T]** Alt+Tab — le 2026-12-05 dans KWin virtuel (« Walk Through
      Windows », sélecteur Nashi chargé sans erreur par
      `kwin-tabbox-preview`), puis confirmé à l'usage le 2026-12-05.
- [ ] **[T]** Mosaïque et effets de KWin
      — le 2026-12-05 dans KWin virtuel : effets chargés et retirés à la
      demande. Mosaïque à la souris à essayer dans la session.
- [x] **[+]** Réglages et style Nashi pour Alt+Tab, mosaïque et effets
      — fait le 2026-12-05 (sélecteur Alt+Tab « Nashi » sans Plasma, par
      défaut dans la session ; page Réglages › Fenêtres, `tst_windowsettings`)
- [x] **[+]** Règles de fenêtres — fait le 2026-12-05 (Réglages › Fenêtres ›
      Règles des applications : premier plan, agrandie, plein écran, sans
      bordure, hors barre des tâches, bureau ; écrit `kwinrulesrc`. Règle
      appliquée par KWin virtuel vérifiée, `tst_windowrules`)
- [x] **[+]** Gestes du pavé tactile — fait le 2026-12-05 (script KWin
      `nashi-gestures` : 3 doigts vers le haut ou le bas, pincement à
      4 doigts ; action choisie dans Réglages › Clavier et souris. Actions,
      chargement et retrait vérifiés dans KWin virtuel, `tst_gesturesettings` ;
      vrais gestes à essayer sur un pavé tactile)
- [x] **[+]** Recherche dans le lanceur : fichiers, calculs, actions système
      — fait le 2026-12-05 (calcul, actions et apps vus hors écran,
      `tst_launchersearch` ; ouverture des fichiers à essayer dans la session)
- [x] **[+]** Visionneuse d'images — fait le 2026-12-04
      (Nashi Photos, testée hors écran)
- [x] **[+]** Bloc-notes — fait le 2026-12-04
      (Nashi Notes, testé hors écran ; saisie et usage réel à essayer)
- [x] **[+]** Éditeur de texte — fait le 2026-12-05
      (Nashi Editor d'après la maquette : onglets, explorateur de projet,
      coloration, rechercher/remplacer ; testé hors écran et par `tst_editor`,
      saisie réelle à essayer)
- [x] **[+]** Lecteur PDF — fait le 2026-12-04
      (Nashi PDF, testé hors écran ; impression à essayer sur une vraie imprimante)
- [x] **[+]** Lecteur audio et vidéo — fait le 2026-12-04
      (Nashi Media, fonctionnement confirmé à l’usage, pochettes des MP3 ajoutées)
- [x] **[+]** Assistant au premier lancement — fait le 2026-12-05
      (`nashi-settings --welcome`, ouvert par le shell à la première
      connexion : apparence, fond d'écran, clavier et dock, raccourcis utiles ;
      jamais montré à qui a déjà réglé son bureau ; à rouvrir depuis
      Réglages › À propos. Ouverture et fermeture vérifiées dans KWin virtuel,
      `tst_welcomestate`)

## Phase 3 : indépendance vis-à-vis de Plasma

### Dépendances à remplacer

- [x] Comptes utilisateurs : page Nashi à la place de `kcm_users`
      — fait le 2026-12-05 (Réglages › Compte par AccountsService et
      polkit : photo, nom, mot de passe, administrateur, création et
      suppression ; `tst_accountsettings` sur un faux service, validé à
      l'usage dans la session)
- [x] Démarrage automatique : page Nashi à la place de `kcm_autostart`
      — fait le 2026-12-05 (Réglages › Démarrage : interrupteur par
      application, ajout d'une application ou d'un script, retrait ; mêmes
      règles que la session, `autostartrules.cpp` ; `tst_autostartsettings`,
      validé à l'usage)
- [x] Écran de connexion : page Nashi à la place de `kcm_plasmalogin`
      — fait le 2026-12-05 (Réglages › Démarrage : connexion automatique,
      compte et session proposés, horloge, fond, copie des réglages ; même
      assistant KAuth que le module de KDE, un seul mot de passe par
      « Appliquer » ; `tst_loginsettings`, validé à l'usage)
- [x] Verrouillage : page Nashi à la place de `kcm_screenlocker`
      — fait le 2026-12-05 (Réglages › Énergie › Verrouillage : délai,
      verrouillage à la veille, délai du mot de passe, fond ; écrit
      `kscreenlockerrc` puis `org.kde.screensaver.configure` ;
      `tst_locksettings`, validé à l'usage)
- [x] Imprimantes : remplacer l'appel à `kcmshell6`
      — fait le 2026-12-05 (Réglages › Imprimantes par libcups : ajout sans
      pilote trouvé ou par adresse, pause, page de test Nashi, suppression,
      file d'impression ; `tst_printersettings` sur un faux CUPS. Pas encore
      essayé avec un vrai serveur CUPS : aucun sur la machine de test)
- [x] **[C]** Mises à jour : Nashi Terminal à la place de Konsole
      — fait le 2026-12-05 (option `--command` de Nashi Terminal, shell
      gardé ouvert ; commande vérifiée hors écran, validé à l'usage)
- [x] **[C]** Couleurs : écrire le schéma avec KConfig à la place de
      `plasma-apply-colorscheme`
      — fait le 2026-12-05 (`kit/colorscheme.cpp` : mêmes groupes et même
      empreinte que Plasma, fondu de KWin et signal « palette changée » ;
      `tst_colorscheme`, validé à l'usage)
- [x] **[C]** Menu : fournir `nashi-applications.menu` à la place de
      `XDG_MENU_PREFIX=plasma-`
      — fait le 2026-12-05 (catégories du lanceur, `.directory` en
      français ; dossier de données propre pour un cache ksycoca distinct
      de Plasma ; `kbuildsycoca6 --menutest`, validé à l'usage)
- [x] Portails : fournir `nashi-portals.conf` (backend KDE conservé au début)
      — fait le 2026-12-05 (`nashi-portals.conf` choisit les backends, lu
      avant `kde-portals.conf` ; la surcharge systemd `nashi-portal-kde.conf`
      reste nécessaire pour le partage d'écran ; ScreenCast
      `AvailableSourceTypes` = 7, validé à l'usage)
- [x] Rendre `xembedsniproxy` facultatif
      — fait le 2026-12-05 (lancé seulement s'il est installé, message dans
      le journal sinon ; `NASHI_XEMBED_PROXY=0` pour s'en passer ou un
      chemin pour en choisir un autre ; seules les icônes XEmbed des vieilles
      applications X11 en dépendent, validé à l'usage)
- [x] Écran de connexion : garder celui de KDE ou choisir un autre gestionnaire
      — décidé le 2026-12-05 : Nashi garde Plasma Login Manager pour le
      moment (**remplacé le 2026-12-07** par Nashi Login Manager sur greetd,
      voir phase 4). KDE l'a choisi pour remplacer SDDM, dont l'avenir est
      incertain ; Réglages › Démarrage le configure déjà par son assistant
      KAuth. À revoir si un autre gestionnaire devient nécessaire.
- [x] Icônes et style Breeze : garder en dépendance ou créer un thème
      — fait le 2026-12-05 : style Qt « Nashi » (`style/`, sur Fusion) pour
      les applications Qt Widgets et Kirigami, chargé par la session à la
      place de Breeze ; le thème d'icônes Nashi dessine aussi les actions
      courantes et hérite de Breeze, Adwaita puis hicolor
      (`tst_nashistyle`). Breeze reste une dépendance indirecte : KWin
      dépend de `breeze`, kiconthemes de `breeze-icons`.
- [x] **[C]** Archives : Files lance Ark pour extraire et compresser ; le
      garder en dépendance ou le remplacer
      — fait le 2026-12-05 : Nashi Archive (`apps/archive`, libarchive) à
      partir de la maquette « Archive » ; Files le lance pour extraire et
      compresser ; zip, tar.*, 7z, rar (lecture), mot de passe, progression
      et annulation ; extraction sans écrasement ni sortie du dossier
      (`tst_archive`). Ark n'est plus nécessaire.
- [x] **[C]** Configuration partagée avec Plasma (énergie, écrans, verrouillage) :
      la séparer ou assumer le partage
      — décidé le 2026-12-05 : partage assumé. Séparer demanderait un
      `XDG_CONFIG_HOME` propre à Nashi, que subiraient aussi les applications
      tierces. Documenté dans `session/README.md`.
- [x] **[C]** Raccourcis : Réglages ouvre encore le module de KDE
      (`systemsettings://kcm_keys`, `apps/settings/qml/ShortcutsPage.qml`) ;
      le remplacer par une page Nashi
      — fait le 2026-12-05 (Réglages › Raccourcis : liste par catégorie,
      modification, retrait, valeur par défaut, refus des touches prises ;
      `tst_globalshortcuts` sur un faux service, liste réelle vue hors écran ;
      modification à essayer dans la session)
- [x] **[C]** Clavier virtuel (fcitx5) : `session/README.md` renvoie aux
      Réglages système de KDE pour le choisir ; proposer ce choix dans
      Nashi Settings
      — fait le 2026-12-05 (Réglages › Clavier et souris › Méthode de saisie,
      `kwinrc` ; `tst_inputmethodsettings` ; changement à essayer dans la
      session)

### Composants conservés

KWin, KDE Frameworks, KScreenLocker, PowerDevil, libkscreen et l'agent polkit :
les réécrire coûterait très cher. Certains peuvent tirer des paquets Plasma.

### Validation

- [x] Lister les dépendances obligatoires et facultatives
      — fait le 2026-12-06 (`DEPENDANCES.md` : compilation et exécution,
      paquets Arch, fonction perdue sans chacune). Rien ne demande
      `plasma-desktop` ; `plasma-workspace` n'arrive que par `powerdevil`,
      `xdg-desktop-portal-kde` et `plasma-login-manager`, tous facultatifs
- [x] Installer et utiliser Nashi dans une machine virtuelle **sans**
      `plasma-desktop`
      — fait le 2026-12-06 sur un portable réel (et non une machine
      virtuelle) : Arch minimale sans bureau, `tools/test/install-arch.sh`
      (mode complet : `plasma-workspace` présent, tiré par PowerDevil, le
      portail KDE et Plasma Login Manager ; `plasma-desktop` absent),
      installation et compilation sans erreur, session fonctionnelle,
      quelques bogues mineurs à noter dans le journal. Reste à essayer :
      `minimal`, sans `plasma-workspace`

## Phase 4 : qualité et diffusion

- [x] README à la racine : captures, dépendances, installation
- [x] PKGBUILD pour Arch (`packaging/arch`, paquet `nashi-de-git`
      construit depuis le dépôt local)
- [x] Dépôt pacman `[nashi]` pour nashi-de et ses applications, comme
      EndeavourOS (`packaging/build-iso.sh --repo-only`)
- [x] ISO live Nashi OS (profil archiso `packaging/iso`, `packaging/build-iso.sh`) :
      démarre sur clé, sur le portable de test (2026-12-06)
- [x] Héberger le dépôt `[nashi]` (GitHub Releases), publié à chaque envoi
      — fait le 2026-12-07 (171fe2b ; mise à jour par `pacman -Syu` appliquée
      sur le portable de test, dépôt ajouté à la main)
- [ ] **[T]** L'installateur ajoute `[nashi]` et initialise le trousseau de
      pacman : à vérifier par une installation depuis une ISO reconstruite
- [ ] Signer les paquets du dépôt `[nashi]`
- [x] **Écran de démarrage et d'arrêt** (thème Plymouth `data/plymouth`)
      - [x] Thème, `nashi-boot-splash enable|disable`, ISO et installateur
            — fait le 2026-12-07 (outil essayé sur une copie des fichiers,
            thème jamais vu tourner)
      - [x] **[T]** Essai sur le portable — validé le 2026-12-07 (a33a738,
            « tout fonctionne du premier coup »)
      - [x] Style de nuit, comme la connexion (`data/plymouth/generate.py`)
            — fait le 2026-12-08 (images vues, animation jamais vue tourner)
      - [ ] **[T]** Nouveau style sur le portable
- [ ] **Nashi Lock** d'après la maquette 1.3.5
      - [x] Mise en page, accessibilité, alimentation et Wi-Fi (module
            `org.nashi.lock`) — fait le 2026-12-07 (`tst_lockscreen`, vu hors
            écran)
      - [x] **[T]** Essai dans la session : verrouiller, déverrouiller,
            veille, boutons du haut (Wi-Fi sur le portable) — validé le
            2026-12-08
      - [ ] « Changer d'utilisateur » : greetd ne sait pas ouvrir une
            seconde session, à revoir avec Nashi Login Manager
- [ ] **Connexion et verrouillage au style Nashi Vision** (début de la
      migration de Vision dans Nashi DE, sans seconde session)
      - [x] Fond de nuit, avatar à halo, salut et barre de mot de passe,
            communs aux deux écrans (`NNight`, `NHalo`, `NPasswordBar`),
            police Ubuntu — fait le 2026-12-08 (`tst_lockscreen`, vus hors
            écran)
      - [ ] **[T]** Essai sur le portable : connexion, verrouillage, veille
      - [x] Résumé « Pendant ton absence » : notifications (avec les
            applications) et fichiers téléchargés depuis le verrouillage,
            d'après un journal que le shell tient dans `$XDG_RUNTIME_DIR`
            (`activityfile.h`) — fait le 2026-12-09 (`tst_activity`,
            `tst_lockscreen`, vu hors écran)
      - [ ] **[T]** Résumé « Pendant ton absence » dans la session : verrouiller,
            recevoir une notification, déverrouiller
      - [x] Pulse à la place des réglages rapides, accueil du bureau (heure,
            salut, « En ce moment ») — fait le 2026-12-08 (`tst_homeinfo`,
            vus hors écran)
      - [ ] **[T]** Pulse et accueil dans la session : boutons, curseurs,
            Wi-Fi, cartes, petit écran du portable
      - [x] Barre « Demande » : sur l'accueil et dans le lanceur, réponses au
            clavier, « volume 30 », « luminosité 60 », « accent menthe » —
            fait le 2026-12-08 (`tst_intents`, vue hors écran)
      - [x] Carte et ligne de téléchargement, « Lumière nuit » dans Pulse,
            Alt+P — fait le 2026-12-08 (`tst_homeinfo`)
      - [ ] **[T]** Barre, Alt+P, lumière nuit et vrai téléchargement dans la
            session
      - [x] Barre « Demande » par défaut, ou le dock au choix (Réglages ›
            Bureau, Meta+Maj+D) — fait le 2026-12-08 (vu sous un KWin
            virtuel)
      - [ ] **[T]** Bascule barre/dock et ouverture de la barre sans effet
      - [x] Espaces : noms (renommer dans la vue d'ensemble), « nouvel
            espace Lecture » et recherche d'un espace dans la barre
            « Demande », nom dans son invite, Meta+1 à Meta+9 — fait le
            2026-12-08 (`tst_workspacenames`, `tst_intents`, vus sous un
            KWin virtuel)
      - [ ] **[T]** Espaces dans la session : Meta+1-9, renommage, fenêtres
            qui suivent l'espace
      - [x] Palette Vision pour le bureau, les applications, les barres de
            titre et les icônes — fait le 2026-12-08 (capturé hors écran en
            clair et en sombre ; à voir dans la session)
      - [x] Barre « Demande » : heure et date, agenda du jour, « cpu » ou
            « lent » (processus le plus gourmand, à terminer sur
            confirmation), « wifi » (liste et interrupteur), « calme »,
            Bluetooth, « pause », « page 3 » et « cherche X dans le pdf »
            (Nashi PDF ouvert, par D-Bus), « extrais X », « capture »,
            « cinéma » et « sous-titres » (Nashi Media, par D-Bus) — fait le
            2026-12-09 (`tst_intents`, `tst_busyprocess`, `tst_homeinfo`,
            vu sous un shell hors écran ; PDF et Media essayés par D-Bus)
      - [ ] **[T]** Barre « Demande » dans la session : chaque demande ci-dessus,
            avec un vrai PDF, une vraie vidéo et le Wi-Fi du portable
      - [x] Pulse : autonomie de la batterie, téléchargements en fond,
            « Aucune alerte », mises à jour en attente dans le résumé
            (`checkupdates`, vérifié trois minutes après le démarrage puis
            toutes les six heures) — fait le 2026-12-09 (`tst_controllogic`,
            `tst_updatewatcher`, vu hors écran)
      - [ ] **[T]** Pulse sur le portable : autonomie, mises à jour en attente
      - [x] Panneau du haut de Vision (marque, puis réseau · volume · date ·
            heure en une ligne qui ouvre Pulse), au choix avec la barre
            classique (Réglages › Bureau, Meta+Maj+T) ; le bouton de session
            passe dans Pulse — fait le 2026-12-09 (`tst_thememanager`, vu hors
            écran dans les deux styles)
      - [ ] **[T]** Bascule panneau Vision/barre classique dans la session,
            avec des icônes de zone de notification et des fenêtres ouvertes
      - [x] Le dock garde son lanceur d'origine (`Launcher.qml`), la barre
            « Demande » est à part (`AskBar.qml`) — 2026-12-09
      - [x] Barre « Demande » séparée du lanceur : seule la barre reste à
            l'écran tant qu'on n'a rien demandé, « apps » ouvre toutes les
            applications ; avec le dock, le lanceur montre les applications
            d'emblée. Dans Pulse : « Sombre » en gros bouton rond, icônes de
            zone de notification (le panneau Vision n'en a plus), choix de
            session en gros boutons (plus le menu de la barre classique) —
            fait le 2026-12-09 (vus hors écran)
      - [ ] **[T]** Icônes de zone de notification dans Pulse (clic, clic droit)
            et choix de session dans la session
- [ ] **Nashi Login Manager** (`apps/greeter`, paquet `nashi-greeter-git`,
      au-dessus de `greetd`, décidé le 2026-12-07 à la place de Plasma Login
      Manager, qui amène `plasma-workspace`, et de SDDM)
      - [x] Écran d'après la maquette, comptes, sessions, alimentation
            — fait le 2026-12-07 (`tst_greeter` avec un faux greetd, vu hors
            écran en français et en anglais)
      - [x] **[T]** Essai sur le portable : `systemctl enable nashi-login`
            — validé le 2026-12-08
      - [x] ISO et installateur sur greetd, connexion automatique comprise
            (`/etc/greetd/nashi.toml`) — fait le 2026-12-08 (`tst_install`,
            `tst_greeter`, fichiers produits relus ; ISO pas reconstruite)
      - [ ] **[T]** ISO reconstruite sur le portable : session live,
            installation avec et sans connexion automatique, déconnexion
      - [x] Réglages › Démarrage sur greetd (`nashi-login-config` avec
            `pkexec`), Plasma Login Manager abandonné — fait le 2026-12-08
            (`tst_loginsettings`, jamais essayé avec le vrai `pkexec`).
            Retirés : réouverture après déconnexion, copie des réglages de
            la session
      - [ ] **[T]** Sur le portable : changer la connexion automatique, le
            fond et l'horloge depuis Réglages, puis redémarrer
      - [x] Boutons réseau (Wi-Fi) et accessibilité (contraste, texte
            agrandi) de l'écran de connexion, comme au verrouillage — fait
            le 2026-12-09 (vu hors écran ; Wi-Fi jamais essayé, pas de carte
            ici ni de polkit pour le compte `greeter`)
      - [ ] **[T]** Sur le portable : Wi-Fi depuis l'écran de connexion
- [x] **nashi-install** : installateur de Nashi OS sur disque, app Nashi
      (pas Calamares) — écrit le 2026-12-06 (39d43d4, 9556a14, aff6c94 ;
      `tst_install`)
- [ ] **[T]** Installation complète sur le portable avec l'ISO actuelle
- [x] Intégration continue : compilation et tests à chaque envoi
      (`.github/workflows/ci.yml`, conteneur Arch ; premier passage à
      vérifier sur GitHub après le premier envoi)
- [x] **[C]** `Binding loop` sur un dialogue de Files : ne se reproduit plus
      (les dix dialogues ouverts hors écran, vides puis avec données :
      aucun avertissement)
- [x] **[C]** `Invalid QML element name "WindowMetrics"` : `WindowMetrics`
      est un espace de noms Qt (`Q_NAMESPACE`), plus un gadget
- [x] **[C]** Traductions : au minimum anglais et français. Texte source en
      français, catalogue anglais par cible (`i18n/<cible>_en.ts`, embarqué),
      chargé par `Nashi::loadTranslations()` (`kit/translations.h`) selon la
      langue du système, anglais en repli. Mise à jour des `.ts` :
      `cmake --build build --target update_translations`
      - [x] Infrastructure, NashiKit, Calculatrice, Notes, Capture,
            Moniteur, Calendrier, Photos, Média, PDF, Éditeur,
            Archive, Disques, USB, Terminal, Fichiers, Réglages
      - [x] Shell (lanceur, dock, panneaux, écran de verrouillage)
      - [x] Fichiers `.desktop` (nom générique, commentaire, mots-clés)
      - [x] Langue de l'ISO live : anglais par défaut (`C.UTF-8`), la
            langue se choisit dans nashi-install
- [ ] Accessibilité : navigation au clavier et lecteur d'écran, surtout dans le shell
      - [x] NashiKit : `NSegmented` au clavier (Tab, flèches) et lisible
            (rôles radio), nom des `NSwitch` repris de leur `SettingRow`
      - [x] Lanceur : tuiles focalisables (Tab, Entrée, Espace, touche
            Menu ou Maj+F10), défilement qui suit le focus
      - [x] Notifications : cartes nommées, bouton × atteignable au clavier
      - [x] Sélecteur de fenêtres (cartes et boutons au clavier, noms
            lisibles) et menu du bureau (rôles de menu)
      - [ ] Reste : essai réel avec Orca (non fait)
- [ ] Découper les gros fichiers (`terminalwindow.cpp`, `apps/files/qml/Main.qml`,
      `apps/media/qml/Main.qml`)
- [x] Nashi Flow « nuit », en shader QML à la place de la page web — fait le
      2026-12-08 (fenêtre 1600×900 : 300 → 76 Mo, processeur 23,9 → 3,1 %
      d'un cœur ; à voir dans la session)
- [ ] Mesurer la mémoire et le démarrage du bureau complet
- [ ] Numéros de version et journal des changements

## Airi : assistante native

Migration d'Airi Mini (Python, Electron, GGUF) en C++/Qt 6 (`apps/airi`),
locale et sans modèle de langage obligatoire.

- [x] **[+]** Phase 1, fondations : application `nashi-airi` sur NashiKit,
      conversations, mémoire, commandes, import et export compatibles avec
      Airi Mini — 2026-12-09
- [ ] **[T]** Reprise de ses vraies données et usage dans la session
- [x] **[+]** Phase 2 : moteur d'intentions en C++ (dictionnaires français et
      anglais, fautes de frappe, demandes multiples, contexte) partagé avec la
      barre « Demande », et actions système avec confirmation — 2026-12-09
- [ ] **[T]** Essai des actions dans la session : son, luminosité, Bluetooth,
      Wi-Fi, espaces, verrouillage, veille, extinction
- [x] **[+]** Personnalité en phrases (`apps/airi/voice`), choisies selon
      `personality`, `mood`, `relationship` et l'heure ; conversation courte
      et réponse sobre en cas de détresse — 2026-12-09
- [ ] **[T]** Relire ses phrases à l'usage et les ajuster
- [x] **[·]** Fermer des applications (par le bureau), rappels (notés par
      Airi, affichés par le bureau), « prépare mon espace de travail » et
      ouverture d'un fichier précis — 2026-12-09
- [ ] **[T]** Dans la session : fermeture d'applications, notification d'un
      rappel, espace de travail, ouverture d'un fichier
- [x] **[·]** Phase 3 : service D-Bus `org.nashi.Airi` (démarré à la demande,
      systemd --user), demandes depuis la barre « Demande », bouton dans
      Pulse ; livrée avec le paquet `nashi-de` — 2026-12-09
- [ ] **[T]** Dans la session : démarrage à la demande après installation,
      « oui » et choix depuis la barre, bouton de Pulse
- [x] **[·]** La barre « Demande » agit directement (actions annoncées,
      commandes et souvenirs compris), page Airi dans Réglages, rappels dans
      Pulse ; la fenêtre d'Airi, hors du menu, sert d'historique — 2026-12-09
- [ ] **[T]** Dans la session : demandes depuis la barre, page Réglages,
      rappels de Pulse
- [ ] **[·]** Phase 4 : voix locale
- [ ] **[·]** Phase 6 : `llama.cpp` en extension facultative

## Retours du 2026-12-10

- [x] **[+]** Barre « Demande » comme dans la maquette Vision : une seule
      barre, qui a le clavier sur le bureau vide, se resserre et réserve sa
      place quand une fenêtre est ouverte ; les applications Nashi lui
      renvoient ce qui est tapé hors d'un champ — refaite le 2026-12-10 après
      un premier essai non concluant (vraies frappes dans un KWin virtuel)
- [x] **[+]** Nashi Torrent d'après la maquette 1.3.5 — fait le 2026-12-10
      (`tst_torrent`, vu hors écran)
- [x] **[T]** Dans la session : barre « Demande » et Torrent — validé à
      l'usage le 2026-12-10
- [ ] **[·]** Icônes grisées dans les applications du lanceur : à identifier
      avec une capture

---

## Journal

Retours dans Plasma, problèmes rencontrés, décisions.

| Date | Note |
|---|---|
| 2026-12-03 | Création de la feuille de route |
| 2026-12-10 | Une fenêtre fermée restait connue du shell le temps de son animation (pont KWin) : corrigé |
| 2026-12-05 | Relecture de la phase 1 : code propre et testé ; boîte de conflit de KDE remplacée par une boîte Nashi, dépendance à Ark ajoutée en phase 3 |
| 2026-12-05 | Lanceur sur Meta et Alt+F1 en reprenant l'action `plasmashell`, comme les touches de volume avec `kmix` : pas de conflit avec Plasma sur le même compte |
| 2026-12-05 | Sélecteur de fichiers Nashi (`NFileDialog`, NashiKit) partout : Files, Réglages (6 sélecteurs), Editor (qui perd le sien) et Archive ; plus aucun dialogue de fichiers du système |
| 2026-12-05 | Configuration partagée avec Plasma assumée ; Nashi DE reste installable sur une Arch ordinaire, Nashi OS viendra par-dessus |
| 2026-12-06 | Essai sur portable réel sans `plasma-desktop` : session fonctionnelle. Verrouillage et veille tombaient sur l'écran de secours de KScreenLocker (fond bleu, aucun déverrouillage) : l'écran de `plasma-desktop` manquait, Nashi fournit maintenant le sien (`data/lockscreen`, `PLASMA_DEFAULT_SHELL`) ; à revérifier sur le portable. Entrée « Plasma (Wayland) » de plasma-workspace choisie par erreur (chargement sans fin) : le script d'installation préchoisit Nashi. Dock : bouton Réglages affiché comme ouvert et inerte, cause non trouvée |
| 2026-12-06 | Deux applications ajoutées, absentes de la maquette : Nashi Disques (`apps/disks`, UDisks2 : volumes, montage, formatage, partitions, SMART) et Nashi USB (`apps/usb` : écriture d'ISO sur une clé, avec vérification, et formatage de clé), même thème que la suite. Testé : lecture des vrais disques de la machine et `tst_disks` (instantané UDisks fabriqué, copie et vérification sur fichiers) ; **non essayé : écriture, formatage et partitionnement sur un vrai support**, à faire avec une clé branchée |
| 2026-12-06 | Dock : le bouton fixe Réglages disparaît, Nashi Settings est une application épinglée par défaut (migration unique pour les docks existants). L'assistant d'accueil devient l'application `org.nashi.Welcome` (même binaire, `nashi-settings --welcome`, icône et entrée de lanceur propres). Écran de verrouillage : fond Nashi par défaut, image de Réglages si choisie |
