# Blood Studio

Outils en Blood pour créer des jeux Roblox. Le produit est le studio, pas un jeu. Architecture : `docs/ARCHITECTURE.md`. À plusieurs : `swarm/README.md`. Nouvelle session : `docs/REPRISE.md`, puis travailler depuis `claude/blood-studio-integration`.

## Préparer la machine

```sh
bash tools/cloud-setup.sh      # une fois : paquets, Blood, Rojo, Lune
export PATH="$HOME/.blood-studio/bin:$PWD/build/tools:$PATH"
make game-tools
```

## Trouver quoi lancer

- `build/studio` : l'état du dossier et sept commandes utiles maintenant.
- `build/studio aide "ce que je veux faire"` : trois commandes à copier, et ce que chacune change. `build/studio aide theme` : tout ce que fait une commande. La liste entière : `docs/COMMANDES.md`, longue, à ne lire que si l'aide ne suffit pas.
- Un jeu est du texte dans `games/NOM`. Neuf : `build/studio game` montre la fiche, `build/studio game FICHE games/NOM` en fait le jeu, joué. Changer : `games/NOM/studio.fiche`, puis `build/studio game games/NOM`.
- Avant de lire un jeu : `build/studio context JEU MOT…`, puis seulement les lignes données. `~` marque un lien à vérifier.
- Avant de fabriquer ou d'écrire une chose courante : `build/studio find MOT…` et `build/studio add JEU`. Ne changer que les réglages d'un kit.
- Plusieurs agents sur un jeu : `build/studio context JEU --zones N`, une zone chacun ; écrire avec `--by NOM`.
- Chaque outil a son guide : `studio/OUTIL/README.md`.

## Vérifier

- `build/studio play JEU` après chaque changement d'un jeu ; `robot`, `note` et `next` disent le reste. Un rapport vide ne prouve rien.
- `cd studio && blood check && blood test PAQUET` après chaque changement du studio ; reconstruire : `bash tools/build-tools.sh NOM`.
- `make smoke` : jeux complets, à lancer souvent. `make smoke-editor` : la fenêtre. `make test` : tout, avant de rendre une tâche. `node --test tests/*.test.mjs` après un changement dans `agents/`.

## Règles

- Le nouveau code est en Blood 0.0.29, tests compris : une épreuve qui lance les vrais programmes est un test Blood avec le paquet `proof`. Seule exception : le Luau généré, qui ne se modifie pas à la main. L'ancien code C, Python, JavaScript et shell reste tant que son remplaçant n'est pas prouvé.
- Ne modifier que les `paths` de sa tâche. S'il faut plus, le dire au chef.
- Même source, même résultat, octet pour octet. Pas de date ni de hasard dans une sortie.
- Ne pas versionner `build/`.
- Ne jamais publier sur Roblox, ni écrire une clé dans le dépôt.
- Un test ignoré n'est pas un test réussi : le signaler.
- `blood guide` et `blood guide std` décrivent le langage. Blood est récent : vérifier plutôt que deviner.
- Une commande nouvelle, ou un exemple qui change, a sa ligne dans `studio/mcp/commands.blood`, puis `build/studio aide --page > docs/COMMANDES.md`. Une épreuve la lance.
