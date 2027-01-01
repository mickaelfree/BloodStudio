# Reprendre le projet dans une nouvelle session

État au 1er janvier 2027. Le propriétaire écrit en français, souvent à la voix : répondre en français simple. « Claude », « Blue » ou « Bloud » veulent souvent dire Blood.

## Ce que veut le propriétaire

Le produit est **le studio**, pas un jeu : une petite IA peu chère doit pouvoir faire de bons jeux Roblox sans coder. Tout en Blood. Les écrans et leur confort (UI/UX) comptent le plus. Le plan et son ordre : [CAHIER-DES-CHARGES.md](CAHIER-DES-CHARGES.md).

## Démarrer

1. Ouvrir ce dépôt. `main` contient tout depuis le 1er janvier 2027 ; le travail continue sur `claude/blood-studio-integration`, puis passe dans `main` avec l’accord du propriétaire.
2. `bash tools/cloud-setup.sh`, puis les commandes de [CLAUDE.md](../CLAUDE.md).
3. `bash tools/integrate.sh` vérifie tout en quatre minutes environ et n'envoie que si tout passe. Avec des noms de tâches, il fusionne d'abord leurs branches.

## À régler sur un nouveau compte Claude

- Connecter GitHub à ce dépôt.
- Hôtes à autoriser pour recevoir un jeu Roblox : `apis.roblox.com`, `fts.rbxcdn.com`, `contentdelivery.roblox.com`. Facultatifs : `setup.rbxcdn.com`, `www.youtube.com`, `i.ytimg.com`.
- Redonner la clé Roblox Open Cloud par le formulaire sécurisé, en-tête `x-api-key`, hôte `apis.roblox.com`. Jamais dans le chat ni dans le dépôt. Ne pas la donner aux agents du swarm.

## Où on en est

Fait et vérifié hors de Roblox : conversion Luau ↔ Blood, kits, 4 styles de 6 écrans, `studio ux` et sa correction, attaques, animations, sons, modèles 3D, rendu et bouton Jouer dans la fenêtre. En vrai : seule la réception d'un jeu Roblox a été essayée.

À faire, dans l'ordre : `studio-game`, puis le juge (`robot`, `note`, `next`, `fix`), la beauté, l'équilibre. Tâches prêtes dans `swarm/tasks/` : `studio-game`, `films-bloodshot`, `metriques-roblox`.

Défauts connus :

- L'archive Linux (`tools/package_linux.py`) ne contient ni `kits/` ni `styles-jeu/`.
- `studio/rbxlx/read.blood` refuse `Rect2D` : un jeu avec une image étirée dans un `.ui` ne repasse pas par ce lecteur.
- `studio ux` peut montrer plusieurs fois le même écran, et son parcours s'arrête à un nombre maximal de boutons.
- Les versions légères des modèles gardent 28 à 42 % des triangles ; le but est 10 à 25 %.
- La fusion automatique attend le déblocage de la facturation GitHub.

## Limites à respecter

- Ne rien publier ni envoyer sur Roblox sans un oui clair du propriétaire ; d'abord un jeu de test vide.
- Ne pas écrire dans `main` ni ouvrir de pull request sans son accord.
- Ce dépôt est public : aucun jeu reçu de Roblox, aucune clé, aucune donnée personnelle.
- 7 agents au plus.
