# Essai sur une vraie machine

Deux scripts pour essayer Nashi DE depuis les sources, sur une Arch installée à
la main (le portable de test). L'ISO et son installateur ne s'en servent pas.

| Script | Ce qu'il fait |
|---|---|
| `install-arch.sh` | installe les dépendances lues dans le PKGBUILD, compile, teste, installe et active les services. `minimal` : sans `plasma-workspace` |
| `check-session.sh` | dans la session ouverte : vérifie les processus, les services D-Bus et le journal. N'écrit rien |

    tools/test/install-arch.sh          # puis redémarrer et choisir « Nashi DE »
    tools/test/check-session.sh         # dans Nashi Terminal

`install-arch.sh` utilise `sudo` et modifie le système : à lancer sur une
machine d'essai.

L'analyse du code, elle, est dans `tools/lint/` (voir ses trois scripts).
