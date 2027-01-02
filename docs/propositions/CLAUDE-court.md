# Blood Studio

Outils en Blood pour créer des jeux Roblox. Un jeu est du texte dans `games/NOM`, décrit par sa fiche `studio.fiche`. Architecture : `docs/ARCHITECTURE.md`. Travail à plusieurs : `swarm/README.md`. Nouvelle session : lire `docs/REPRISE.md` et travailler depuis `claude/blood-studio-integration`.

## Préparer la machine

```sh
bash tools/cloud-setup.sh      # une fois : paquets, Blood, Rojo, Lune
export PATH="$HOME/.blood-studio/bin:$PWD/build/tools:$PATH"
make game-tools
```

## Faire et changer un jeu

- Depuis une idée écrite dans `idee.txt` : `build/studio plan jeu idee.txt games/NOM` rend le jeu entier, joué et noté.
- Changer : `build/studio plan change games/NOM "le boss est trop dur" --write`, ou modifier `games/NOM/studio.fiche` puis `build/studio plan jeu games/NOM`.
- Tout le reste : `build/studio aide "ce que je veux faire"` donne trois commandes à copier, `build/studio NOM --help` dit ce que fait une commande, `build/studio aide --chapitre NOM` donne un chapitre.

## Avant de faire

- Lire un jeu : `build/studio context JEU MOT…` d'abord, puis seulement les lignes données. `~` marque un lien à vérifier.
- Fabriquer un modèle, un son, un écran, une animation, une matière, un dessin, un thème ou une carte : `build/studio find MOT…` d'abord, puis `--add JEU`. `--licences JEU` dit ce que le jeu a pris sans licence.
- Écrire une fonction courante (sauvegarde, monnaie, boutique, pets, achats) : `build/studio add JEU` d'abord. Changer seulement les réglages d'un kit.
- Plusieurs agents sur un jeu : `build/studio context JEU --zones N`, une zone chacun, et `--by NOM` à chaque écriture.
- Une barrière de la fiche : le jeu doit ouvrir les blocs `Wall_NOM`. Une variante garde les prix du premier jeu.

## Vérifier

- `build/studio play games/NOM` après chaque changement d'un jeu, puis `build/studio robot games/NOM` et `build/studio note games/NOM`. Un rapport vide du robot ne prouve rien. Deux barèmes de la note ne se comparent pas.
- `make smoke` souvent : jeux complets, de Blood à la place relue. `make smoke-editor` après un changement de la fenêtre.
- `make check` : types, lint et tests Blood. `make test` : tout, avant de rendre une tâche.
- `node --test tests/*.test.mjs` après un changement dans `agents/`.
- `build/studio proof --all` : les épreuves qui lancent les vrais programmes.

## Règles

- Le nouveau code est en Blood 0.0.29. Tests compris : une épreuve qui lance les vrais programmes est un test Blood avec le paquet `proof`. Seule exception : le Luau généré. L'ancien code C, Python, JavaScript et shell reste en place tant que son remplaçant n'est pas prouvé (`docs/MISSION.md`, `docs/REPRISE.md`).
- Ne modifier que les `paths` de sa tâche. S'il faut plus, le dire au chef.
- Même source, même résultat, octet pour octet. Pas de date ni de hasard dans une sortie.
- Un jeu est du texte dans `games/NOM`. Ne pas versionner `build/`.
- Le Luau généré ne se modifie pas à la main.
- Ne jamais publier sur Roblox, ni écrire une clé dans le dépôt.
- Un test ignoré n'est pas un test réussi : le signaler.
- `blood guide` et `blood guide std` décrivent le langage. Blood est récent : vérifier plutôt que deviner.
