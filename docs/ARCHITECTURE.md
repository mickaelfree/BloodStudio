# Architecture de Blood Studio

But : passer d'une idée à un jeu Roblox testable le plus vite possible, avec tous les outils en Blood et de nombreux agents en parallèle.

## Le principe

**Un jeu est un dossier de texte. La place Roblox est fabriquée à la fin.** Le propriétaire, les agents et la CI utilisent la même commande, `studio`.

```
code/shared/*.blood  →  ReplicatedStorage (modules)
code/server/*.blood  →  ServerScriptService
code/client/*.blood  →  StarterPlayerScripts
maps/*.scene         →  Workspace, un dossier par carte
models/*.scene       →  ReplicatedStorage/Models
ui/*.ui              →  StarterGui
tests/*.blood        →  tests natifs, absents du jeu
studio.game          →  name MonJeu
```

Un fichier par carte, écran ou script : deux agents peuvent travailler sur le même jeu sans se gêner.

## La commande `studio`

| Commande | Effet |
| --- | --- |
| `studio new DOSSIER` | Crée un petit jeu qui fonctionne déjà. |
| `studio check DOSSIER` | Vérifie tout et liste les erreurs par fichier. |
| `studio build DOSSIER` | Écrit `build/NOM.rbxlx`, à ouvrir dans Roblox Studio. |
| `studio test DOSSIER` | Exécute les règles du jeu en Blood natif. |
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
| 3D | Sculta | `sculta` | à brancher |
| Images | Blood Photo | `studio/photo` | à brancher |
| Sons | Audio | `studio/audio` | à brancher |
| Effets, miniatures | Art | `art` | à brancher |
| Éditeur graphique | Portage de Rustudio | `studio/native` | ouvre et enregistre les cartes |

## Le jeu dans Blood Studio

**File → Open**, puis choisir le fichier `studio.game` du jeu, ou `build/BloodStudio games/CoinRush/studio.game`.

- **Recevoir :** toutes les 10 secondes, l'éditeur suit la branche Git du dossier. Le travail fusionné par les agents apparaît dans la fenêtre, sans perdre la position de la caméra. Rien ne bouge pendant une modification ou une partie.
- **Envoyer :** enregistrer écrit chaque carte modifiée dans son fichier, puis crée une version Git et l'envoie sur la branche suivie. Une carte invalide n'est pas envoyée.
- **Conflit :** si la même carte a changé en ligne, aucune version n'est écrasée et l'éditeur le dit.

Un nouveau bloc va dans la dernière carte. Dans un fichier `.scene` modifié, seuls les commentaires du début sont gardés.

**Jouer** simule aujourd'hui le personnage et les collisions. Les scripts du jeu n'y sont pas encore exécutés : c'est la tâche `test-simulateur`. Rien n'est envoyé à Roblox par cette synchronisation.

Test : `make smoke-editor`.

## Trois niveaux de test

1. **Blood natif** : règles pures du jeu, avec `studio test`.
2. **Simulateur** : partie complète sans Roblox. À créer, tâche `test-simulateur`.
3. **Roblox Studio** : validation finale par une personne. La publication demande toujours son accord.

## Limites actuelles

- Le fichier produit est un `.rbxlx`. Le `.rbxl` binaire est la tâche `moteur-rbxl`.
- Les modules qui appellent Roblox sont compilés, mais pas exécutés par les tests.
- Les cartes contiennent des blocs, points d'apparition et sièges.
- Il reste du Python et du Node autour des outils. Ils sont remplacés tâche par tâche.
- L'ouverture sans perte d'un `.rbxl` existant n'est pas prise en charge.

## Le swarm

Une session cloud par agent, une tâche par branche, un chef qui fusionne et relance. Règles et plafond : [`swarm/README.md`](../swarm/README.md).
