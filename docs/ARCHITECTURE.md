# Architecture de Blood Studio

[Sommaire](../README.md#toutes-les-pages)

But : passer d'une idée à un jeu Roblox testable le plus vite possible, avec tous les outils en Blood et de nombreux agents en parallèle.

## Le principe

**Un jeu est un dossier de texte. La place Roblox est fabriquée à la fin.** Le propriétaire, les agents et la CI utilisent la même commande, `studio`.

```
code/shared/*.blood  →  ReplicatedStorage (modules)
code/server/*.blood  →  ServerScriptService
code/client/*.blood  →  StarterPlayerScripts
maps/*.scene         →  Workspace, un dossier par carte
maps/*.place         →  modèles posés dans Workspace : Arbre 10 0 5 [quarts de tour, ou RX RY RZ en degrés]
pieces/*.piece, maps/*.pieces →  pièces et leurs poses : un Model par pose, objets simples (studio/prefab)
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
| `studio build DOSSIER` | Écrit `build/NOM.rbxlx`, à ouvrir dans Roblox Studio, et `build/NOM.rbxl`. |
| `studio desk DOSSIER` | La fenêtre : voir, changer, jouer : [`studio/desk/README.md`](../studio/desk/README.md). |
| `studio add`, `studio find` | Des morceaux de jeu prêts : [`kits/README.md`](../kits/README.md) ; tout ce qui existe déjà, cherché par un mot : [`studio/find/README.md`](../studio/find/README.md). |
| `studio context DOSSIER MOT…` | Les seules lignes utiles à un changement : [`VITE.md`](VITE.md). |
| `studio ui`, `studio ux` | Des écrans dans un style, puis leur contrôle : [`ECRANS.md`](ECRANS.md), [`UX.md`](UX.md). |
| `studio model`, `anim`, `vfx`, `sons` | Modèles, mouvements, attaques et sons : [`MODELES.md`](MODELES.md), [`ANIMATIONS.md`](ANIMATIONS.md), [`ATTAQUES.md`](ATTAQUES.md), [`studio/audio/README.md`](../studio/audio/README.md). |
| `studio replay DOSSIER PARTIE` | Revoir une partie, un instant, un objet : [`studio/replay/README.md`](../studio/replay/README.md). |
| `studio arret DOSSIER PARTIE` | S'arrêter dans un script, lire et changer une valeur, remonter à la cause : [`studio/vm/arret/README.md`](../studio/vm/arret/README.md). |
| `studio variant`, `studio plan` | Un autre jeu sur la même progression ; beaucoup de jeux d'une page d'idées : [`studio/variant`](../studio/variant/README.md), [`studio/plan`](../studio/plan/README.md). |
| `studio api check DOSSIER` | Les noms que Roblox ne connaît pas : [`studio/api/README.md`](../studio/api/README.md). |
| `studio kit` | Un kit depuis une fiche ; le contrôler, en sortir un d'un jeu, le donner, en recevoir : [`KITS.md`](KITS.md). |
| `studio plugin`, `studio pack` | Ajouter un outil ; copier le studio ailleurs : [`PLUGINS.md`](PLUGINS.md), [`INSTALLER.md`](INSTALLER.md). |
| `studio pull`, `push`, `convert`… | Un jeu qui existe déjà sur Roblox : [`ROBLOX.md`](ROBLOX.md). |
| `studio test DOSSIER` | Exécute les règles du jeu en Blood natif. |
| `studio play DOSSIER` | Joue chaque fichier de `play/` avec les vrais scripts et vérifie le résultat. |
| `studio robot DOSSIER [--json]` | Un faux joueur essaie tout le jeu, puis triche, et dit les défauts : [`studio/robot/README.md`](../studio/robot/README.md). |
| `studio debut DOSSIER [--json]` | Les cinq premières minutes d'un débutant : trous, silences, et la ligne à changer, essayée sur une copie : [`studio/debut/README.md`](../studio/debut/README.md). |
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
| `studio share DOSSIER` | Enregistre les cartes dans Git et les envoie en ligne. `ok` faux et sortie 2 si rien n'est publié : le message dit comment continuer. |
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
| Planches d'effets | Art | `art` | à part : [`PHOTO.md`](PHOTO.md) |
| Fenêtre | `studio desk` | `studio/desk` | ouvre, joue et enregistre le jeu |

## La fenêtre

`build/studio desk games/CoinRush` ouvre le jeu : scène, réglages, historique, scripts, et **Jouer** avec les vrais scripts et les écrans du jeu. Un changement fait par une IA ou un autre programme y apparaît en une demi-seconde environ. Mode d'emploi : [`studio/desk/README.md`](../studio/desk/README.md). Celle d'avant : [`DESKTOP.md`](DESKTOP.md).

Un jeu dans Git reçoit seul ce que les autres publient. Si la même chose a changé des deux côtés, rien n'est écrasé et la fenêtre le dit. Rien n'est envoyé à Roblox par cette synchronisation.

## Trois niveaux de test

1. **Blood natif** : règles pures du jeu, avec `studio test`.
2. **Simulateur** : partie complète sans Roblox, avec `studio play` ou le bouton Jouer de la fenêtre. Limites : [`studio/sim/README.md`](../studio/sim/README.md).
3. **Roblox Studio** : validation finale par une personne. La publication demande toujours son accord.

Les pages ont aussi leur essai, [`docs/epreuve`](epreuve/pages.blood) : chaque lien, fichier, commande et option cités doivent exister, et les blocs `sh` des guides sont lancés mot à mot sur une copie.

```sh
cd docs/epreuve && blood test --timeout 300
```

## Limites actuelles

- Roblox ne joue que des sons, images, modèles et animations déjà envoyés chez lui. Leurs numéros restent vides jusque-là. Dans un `.sound`, ajouter `asset NUMÉRO`.
- Les métriques décrivent le jeu et ses parties simulées. Les vrais chiffres des joueurs demandent un accès à l'API Roblox.
- Il reste du C, du Python, du Node et du shell autour des outils : la liste est dans [`REPRISE.md`](REPRISE.md).

Ce qui manque : [`MANQUES.md`](MANQUES.md).

## Le swarm

Une session cloud par agent, une tâche par branche, un chef qui fusionne et relance. Règles et plafond : [`swarm/README.md`](../swarm/README.md).
