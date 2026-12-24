# Mesures

Ce que coûte le bureau, en chiffres. Pour refaire une mesure, dans une session
Nashi, sans toucher à rien pendant ce temps :

    tools/measure/measure.sh        # 30 secondes, ne fait que lire

100 % de processeur = un cœur entier. PSS : la mémoire d'un processus, avec sa
part seulement de ce qu'il partage avec les autres.

## Référence : PC principal, 2026-12-24

Écran 1920×1080 à 144 Hz, 12 fils d'exécution, 31 Go. Une seule mesure ; les
fenêtres ouvertes n'ont pas été notées.

| | |
|---|---:|
| `nashi-desktop`, au repos | 6,9 % |
| `kwin_wayland`, au repos | 5,1 % |
| `nashi-desktop`, mémoire (PSS) | 147 Mo |
| Toute la session (bureau, KWin, services) | 657 Mo |
| Machine : noyau, initrd et services | 9,5 s |
| Du départ de KWin au lancement du bureau | 1,29 s |
| Du départ de KWin au bureau prêt | 1,46 s |

## Ce qui reste à regarder

- **La batterie**, sur le portable, secteur débranché : le script donne les
  watts. Comparer l'écran au repos (ciel animé) et une fenêtre ouverte (R13).
- **L'aura** redessine tout le fond 10 fois par seconde derrière les fenêtres, et
  le ciel suit la cadence de l'écran quand rien n'est ouvert. À décider avec les
  watts du portable.
- **Les réveils** : `nashi-desktop` se réveille 900 à 1000 fois par seconde,
  répartis entre une douzaine de fils ; aucun ne domine.
- **Le démarrage** : la veille, le bureau était prêt en 1,21 s. Un seul essai de
  chaque côté : à revoir si l'écart se répète.
