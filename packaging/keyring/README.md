# Clé des paquets Nashi

Les paquets et la base du dépôt `[nashi]` sont signés avec cette clé.
Le paquet `nashi-keyring` l'installe dans `/usr/share/pacman/keyrings` et
l'ajoute au trousseau de pacman (`pacman-key --populate nashi`).

- `nashi.gpg` : la clé publique
- `nashi-trusted` : son empreinte, approuvée par pacman
- `nashi-revoked` : les clés révoquées (aucune)

La clé privée n'est jamais dans le dépôt : GitHub Actions la reçoit par le
secret `NASHI_SIGNING_KEY`.
