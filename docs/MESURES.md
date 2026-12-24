# Mesures

Ce que coûte le bureau, en chiffres. Pour refaire une mesure, dans une session
Nashi, sans toucher à rien pendant ce temps :

    tools/measure/measure.sh        # 30 secondes, ne fait que lire

100 % de processeur = un cœur entier. PSS : la mémoire d'un processus, avec sa
part seulement de ce qu'il partage avec les autres.

## PC principal, 2026-12-23

Session installée le matin même, donc **avant** les corrections ci-dessous. Un
écran 1920×1080 à 144 Hz, 12 fils d'exécution, 31 Go. Des applications étaient
ouvertes (éditeur, Firefox) : KWin travaille aussi pour elles.

| | |
|---|---|
| Machine : noyau, initrd et services | 9,5 s |
| Du départ de KWin au lancement du bureau | 0,66 s |
| Du départ de KWin au bureau prêt | **1,21 s** |
| `nashi-desktop`, au repos | **20 %** de processeur, 129 Mo (PSS) |
| `kwin_wayland`, au repos | **11 à 15 %**, 331 Mo (RSS, son PSS ne se lit pas) |
| Toute la session (bureau, KWin, services) | environ 610 Mo |

Le démarrage et la mémoire sont bons. Le processeur au repos ne l'était pas.

## Ce qui a été corrigé

- **La lumière d'Airi** montait et descendait de 3 px par une animation sans
  fin : la barre se redessinait à la cadence de l'écran, 144 fois par seconde.
  Le même mouvement suit maintenant un minuteur, 12 fois par seconde.
- **Le pont KWin** envoyait la liste des fenêtres à chaque changement. Les
  changements rapprochés partent ensemble, au plus un envoi toutes les 40 ms.

Avant et après, dans deux KWin imbriqués et identiques (écran virtuel, une
fenêtre ouverte) :

| | Avant | Après |
|---|---:|---:|
| Bureau au repos | 7,5 % | **4,5 %** |
| KWin au repos | 5,3 % | **2,4 %** |
| Envois du pont en 5 s, titre changé toutes les 5 ms | 1002 | **121** |
| Bureau pendant ce temps | 33 % | **11 %** |

Un seul essai de chaque : l'ordre de grandeur compte, pas la décimale.

## PC principal, 2026-12-24, après les corrections

La vraie session, réinstallée la veille au soir. Une seule mesure ; les fenêtres
ouvertes n'ont pas été notées.

| | Avant | Après |
|---|---:|---:|
| `nashi-desktop`, au repos | 20 % | **6,9 %** |
| `kwin_wayland`, au repos | 11 à 15 % | **5,1 %** |
| `nashi-desktop`, mémoire (PSS) | 129 Mo | 147 Mo |
| Toute la session | environ 610 Mo | 657 Mo |
| Machine : noyau, initrd et services | 9,5 s | 9,5 s |
| Du départ de KWin au lancement du bureau | 0,66 s | 1,29 s |
| Du départ de KWin au bureau prêt | 1,21 s | 1,46 s |

Le gain au repos est confirmé, et plus grand que dans KWin imbriqué. Le bureau a
été prêt un quart de seconde plus tard : un seul démarrage de chaque côté, à
revoir si cela se répète.

`nashi-desktop` se réveille environ 900 à 1000 fois par seconde, répartis entre
une douzaine de fils (Wayland, rendu, pilote graphique) : aucun ne domine, le
premier en fait 214.

## Reste à mesurer

- **La batterie**, sur le portable, secteur débranché : le script donne les
  watts. Comparer l'écran au repos (ciel animé) et une fenêtre ouverte.
- **L'aura** redessine encore tout le fond 10 fois par seconde derrière les
  fenêtres, et le ciel suit la cadence de l'écran quand rien n'est ouvert. À
  décider avec les watts du portable.
