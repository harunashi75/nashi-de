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
| `src/autospaces.*`, `tests/tst_autospaces.cpp` | Les espaces automatiques | Un seul espace ; les activités viendront |

L'historique de chaque fichier reste lisible avec `git log --follow old/<chemin>`.
