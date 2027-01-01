# Architecture de Blood Studio

But : passer d'une idée à un jeu Roblox testable le plus vite possible, avec tous les outils en Blood et de nombreux agents en parallèle.

## Le principe

**Un jeu est un dossier de texte. La place Roblox est fabriquée à la fin.** Le propriétaire, les agents et la CI utilisent la même commande, `studio`.

```
code/shared/*.blood  →  ReplicatedStorage (modules)
code/server/*.blood  →  ServerScriptService
code/client/*.blood  →  StarterPlayerScripts
maps/*.scene         →  Workspace, un dossier par carte
maps/*.place         →  modèles posés dans Workspace : Arbre 10 0 5 [quarts de tour]
models/*.scene       →  ReplicatedStorage/Models
models/*.sculta      →  modèle Sculta converti en blocs, même destination
ui/*.ui              →  StarterGui
play/*.play          →  parties jouées et vérifiées sans Roblox
images/*.photo       →  icône ou miniature retouchée par Blood Photo
sounds/*.sound       →  bruitage ou musique WAV
videos/*.video       →  film MP4 d'une partie, paysage ou vertical ; `vue epaule|dessus|orbite`, `hauteur`, `distance`, `title`
films/*.film         →  bande-annonce montée, paysage ou vertical (studio film)
pixels/*.pixel       →  planche de pixel art (studio pixel)
tests/*.blood        →  tests natifs, absents du jeu
studio.game          →  name MonJeu
```

Un jeu Roblox déjà existant a un dossier un peu différent : [`docs/ROBLOX.md`](ROBLOX.md).

Un fichier par carte, écran ou script : deux agents peuvent travailler sur le même jeu sans se gêner.

## La commande `studio`

| Commande | Effet |
| --- | --- |
| `studio game FICHE DOSSIER` | Fait un jeu entier depuis un texte de 40 lignes : [`studio/game/README.md`](../studio/game/README.md). |
| `studio new DOSSIER` | Crée un petit jeu qui fonctionne déjà. |
| `studio check DOSSIER` | Vérifie tout et liste les erreurs par fichier. |
| `studio build DOSSIER` | Écrit `build/NOM.rbxlx`, à ouvrir dans Roblox Studio. |
| `studio test DOSSIER` | Exécute les règles du jeu en Blood natif. |
| `studio play DOSSIER` | Joue chaque fichier de `play/` avec les vrais scripts et vérifie le résultat. |
| `studio robot DOSSIER [--json]` | Un faux joueur essaie tout le jeu, puis triche, et dit les défauts : [`studio/robot/README.md`](../studio/robot/README.md). |
| `studio ways FICHE DOSSIER`, `ways diff`, `ways take` | Trois directions jouables d'une même fiche, leur écart mesuré, et une seule pièce d'un jeu dans un autre : [`studio/ways/README.md`](../studio/ways/README.md). |
| `studio world FICHE.world JEU` | Une vraie carte depuis un texte et une graine : relief, eau, chemins, ponts, grottes, biomes, et la preuve que tout est atteignable : [`studio/world/README.md`](../studio/world/README.md). |
| `studio theme JEU [MOT]`, `studio map JEU` | Un mot change carte, lumière, matières, écrans, effets et sons ensemble : [`studio/theme/README.md`](../studio/theme/README.md). |
| `studio state`, `query`, `change`, `undo`, `redo` | Ce que le jeu contient, puis un changement contrôlé par révision : [`studio/ops/README.md`](../studio/ops/README.md). |
| `studio balance JEU` | Trente jours pour trois joueurs, et des prix : [`studio/balance/README.md`](../studio/balance/README.md). |
| `studio lang JEU` | Relève les textes des joueurs et garde leurs traductions : [`studio/lang/README.md`](../studio/lang/README.md). |
| `studio texture`, `studio pixel`, `studio film` | Matières sans couture, pixel art, bande-annonce : [`studio/texture`](../studio/texture/README.md), [`studio/pixel`](../studio/pixel/README.md), [`studio/film`](../studio/film/README.md). |
| `studio mcp` | Toutes ces commandes pour une autre IA : [`studio/mcp/README.md`](../studio/mcp/README.md). |
| `studio proof [--all, h0, audit, faults]` | Lance les vrais programmes et dit ce qui est prouvé : [`studio/proof/README.md`](../studio/proof/README.md). |
| `studio compat` | Ce que le studio lit, change, joue et réécrit de chaque fichier Roblox : [`COMPATIBILITE.md`](COMPATIBILITE.md). |
| `studio note DOSSIER`, `next`, `fix --write`, `cost` | Une note sur 100, la prochaine action, les corrections sûres, et le temps de chaque script. |
| `studio make DOSSIER` | Fait tout : jeu, parties, images, sons, vidéos, `build/metrics.json` et la page `build/NOM.html`. |
| `studio sync DOSSIER` | Récupère la dernière version Git et rafraîchit la vue de l'éditeur. |
| `studio share DOSSIER` | Enregistre les cartes dans Git et les envoie en ligne. |
| `studio swarm DOSSIER [PLAFOND [ACTIVES]]` | Choisit les prochaines tâches sans conflit de fichiers. |

Sortie JSON. Code 0 : réussi, 1 : fichier ou programme inaccessible, 2 : sources à corriger. `studio build` se passe de Rojo, Node et Python.

## Les outils

| Besoin | Outil | Dossier | Dans `studio build` |
| --- | --- | --- | --- |
| Code | Transpileur Blood → Luau | `studio/transpile` | oui |
| Cartes | Scènes | `studio/scene` | oui |
| Interface | Écrans `.ui` | `studio/ui` | oui |
| Assemblage | Commande `studio` | `studio/forge` | oui |
| 3D | Sculta | `sculta` | oui |
| Simulateur | Roblox simulé en Luau | `studio/sim` | `studio play` |
| Images | Blood Photo, en Blood | `studio/paint` | `studio make` |
| Sons | Audio | `studio/audio` | `studio make` |
| Vidéos | Rendu en Blood, MP4 par `studio/clip` | `studio/forge` | `studio make` |
| Effets | Art | `art` | à brancher |
| Éditeur graphique | Portage de Rustudio | `studio/native` | ouvre, joue et enregistre le jeu |

## Le jeu dans Blood Studio

**File → Open**, puis choisir le fichier `studio.game` du jeu, ou `build/BloodStudio games/CoinRush/studio.game`.

- **Recevoir :** toutes les 10 secondes, l'éditeur suit la branche Git du dossier. Le travail fusionné par les agents apparaît dans la fenêtre, sans perdre la position de la caméra. Rien ne bouge pendant une modification ou une partie.
- **Envoyer :** enregistrer écrit chaque carte modifiée dans son fichier, puis crée une version Git et l'envoie sur la branche suivie. Une carte invalide n'est pas envoyée.
- **Conflit :** si la même carte a changé en ligne, aucune version n'est écrasée et l'éditeur le dit.

Un nouveau bloc va dans la dernière carte. Dans un fichier `.scene` modifié, seuls les commentaires du début sont gardés.

**Jouer** exécute les vrais scripts avec le simulateur : les pièces apparaissent, se ramassent et la victoire s'affiche dans Output, avec les textes de l'écran du joueur. L'interface n'est pas encore dessinée sur la vue et ses boutons ne se cliquent pas ici. Un script qui déplace le personnage n'a pas d'effet sur lui. Une partie dure dix minutes au plus.

Les blocs posés par un fichier `.place` se déplacent dans ce fichier, pas à la souris. Rien n'est envoyé à Roblox par cette synchronisation.

Test : `make smoke-editor`.

## Trois niveaux de test

1. **Blood natif** : règles pures du jeu, avec `studio test`.
2. **Simulateur** : partie complète sans Roblox, avec `studio play` ou le bouton Jouer. Limites : [`studio/sim/README.md`](../studio/sim/README.md).
3. **Roblox Studio** : validation finale par une personne. La publication demande toujours son accord.

## Limites actuelles

- Le fichier produit est un `.rbxlx`. Le `.rbxl` binaire est en cours : [`docs/ROBLOX.md`](ROBLOX.md).
- Roblox ne joue que des sons déjà envoyés sur son site. Ajouter `asset NUMÉRO` dans le `.sound` pour créer l'objet Sound.
- Les métriques décrivent le jeu et ses parties simulées. Les vrais chiffres des joueurs demandent un accès à l'API Roblox.
- Les cartes contiennent des blocs, points d'apparition et sièges.
- Il reste du Python et du Node autour des outils. Ils sont remplacés tâche par tâche.

Ce qui reste à intégrer : [`CAHIER-DES-CHARGES.md`](CAHIER-DES-CHARGES.md).

## Le swarm

Une session cloud par agent, une tâche par branche, un chef qui fusionne et relance. Règles et plafond : [`swarm/README.md`](../swarm/README.md).
