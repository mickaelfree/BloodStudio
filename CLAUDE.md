# Blood Studio

Outils en Blood pour créer des jeux Roblox. Architecture : `docs/ARCHITECTURE.md`. Travail à plusieurs : `swarm/README.md`. Nouvelle session : lire `docs/REPRISE.md` et travailler depuis `claude/blood-studio-integration`.

## Préparer la machine

```sh
bash tools/cloud-setup.sh      # une fois : paquets, Blood, Rojo, Lune
export PATH="$HOME/.blood-studio/bin:$PWD/build/tools:$PATH"
make game-tools
```

## Aller vite sur un jeu

- Nouveau jeu : `build/studio game` montre la fiche, un texte de 40 lignes ; `build/studio game FICHE games/NOM` en fait le jeu entier, joué. Pour le changer : modifier `games/NOM/studio.fiche`, puis `build/studio game games/NOM`.
- Avant de lire un jeu : `build/studio context JEU MOT…` (ou `--who NOM`, `--map`). Lire ensuite seulement les lignes données. `~` marque un lien à vérifier.
- Avant de fabriquer un modèle, un son, un écran ou une animation : `build/studio find MOT…`, puis `--add JEU`.
- Avant d'écrire une fonction courante : `build/studio add JEU` donne les morceaux prêts (sauvegarde, monnaie, boutique, pets, cadeau du jour, achats). Changer seulement leurs réglages.
- Plusieurs agents sur un jeu : `build/studio context JEU --zones N`, une zone chacun.

## Vérifier

- `build/studio play games/NOM` : joue les parties de `play/` sans Roblox, en quelques millisecondes. Après chaque changement d'un jeu.
- `build/studio robot games/NOM` : un faux joueur essaie tout le jeu, puis triche, et dit les défauts. Trouve ce qu'une partie écrite ne voit pas.
- `build/studio note games/NOM` : une note sur 100 et chaque point perdu ; `next` donne la prochaine action, `fix --write` corrige ce qui est sûr.
- `build/studio make games/NOM` : jeu, images, sons, vidéos, métriques et page `build/NOM.html`.
- `make smoke` : jeux complets, de Blood à la place relue. À lancer souvent.
- `make smoke-editor` : un jeu ouvert dans la fenêtre reçoit et publie des changements.
- `make check` : types, lint et tests Blood.
- `make test` : tout, y compris les tests Python. Avant de rendre une tâche.
- `node --test tests/*.test.mjs` après un changement dans `agents/`.

## Règles

- Le nouveau code est en Blood 0.0.29. Tests compris : une épreuve qui lance les vrais programmes est un test Blood avec le paquet `proof`. Seule exception : le Luau généré. L'ancien code C, Python, JavaScript et shell reste en place tant que son remplaçant n'est pas prouvé (`docs/MISSION.md`, `docs/REPRISE.md`).
- Ne modifier que les `paths` de sa tâche. S'il faut plus, le dire au chef.
- Même source, même résultat, octet pour octet. Pas de date ni de hasard dans une sortie.
- Un jeu est du texte dans `games/NOM`. Ne pas versionner `build/`.
- Le Luau généré ne se modifie pas à la main.
- Ne jamais publier sur Roblox, ni écrire une clé dans le dépôt.
- Un test ignoré n'est pas un test réussi : le signaler.
- `blood guide` et `blood guide std` décrivent le langage. Blood est récent : vérifier plutôt que deviner.
