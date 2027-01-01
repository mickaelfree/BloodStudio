# Ce que les autres font mieux

55 dépôts et 20 fichiers de Rustudio, tous ouverts, pour savoir quoi améliorer ici. Rien n'en est installé, lancé par le studio ni copié dans le produit.

- `projets.blood` : une ligne par dépôt, avec la révision, la licence, ce qui a été lu et la décision.
- `rustudio.blood` : les 20 fichiers, ce que nous avons à la place, l'écart et l'épreuve à écrire.
- `essais.blood` : les écarts qui se montrent dans un petit jeu.
- `api.txt` : toutes les classes, tous les types et toutes les énumérations de Roblox.
- `api-etat.txt` : ce que le simulateur en connaît, et ce que nos kits emploient.
- `taches/` : les tâches prêtes. Pour en prendre une : `cp references/taches/ID.task swarm/tasks/`.

```sh
cd references && blood check && blood test            # refuse une décision sans révision, licence, lecture ou preuve
blood build --release references.main --opt 2 -o ../build/references && cd ..
build/references                                      # le registre
build/references essais                               # « ouvert » ou « fermé » pour chaque écart jouable
build/references etat                                 # refait api-etat.txt, après un changement du simulateur ou d'un kit
build/references api DOSSIER                          # refait api.txt depuis une copie de Roblox/creator-docs
```

**Joué** : montré par un vrai essai. **Lu** : vu dans le code, pas encore essayé.

## Les dix idées, la plus utile d'abord

| | Idée | Preuve | Tâche |
| --- | --- | --- | --- |
| 1 | **Un jeu déjà fait ne reçoit jamais la correction d'un kit**, et rien ne le dit. Wally retient la version exacte de chaque morceau ; Git fusionne à trois. | Joué : kit changé, `studio add` refait, réponse « ok », aucun fichier. Dans `swarm/essais/MineRush`, 9 fichiers de kits sur 19 sont d'anciennes versions, octet pour octet. | `kits-a-jour` |
| 2 | **Rien ne tombe dans le simulateur.** bbox3d, un moteur physique tout en Blood, se construit avec notre version. | Joué : E8. bbox3d : construit en 4,7 s ; une pièce se pose à 0,598 pour 0,6 ; 1000 pièces pendant deux secondes en 0,14 s, deux fois les mêmes nombres. | `chute` |
| 3 | **Deux mouvements sur la même propriété se battent.** Roblox annule le premier. Écrans, images et films en dépendent : les kits citent les `Tween` sur 51 lignes. | Joué : E9, la pièce reste à 0,86 au lieu de 0. Règle : `Tween.yaml` 18-22. | `mouvements-justes` |
| 4 | **Un nom faux passe partout.** | **Fermé** : `studio check` et `studio api check` donnent le fichier, la ligne et le bon nom ; le simulateur s'arrête sur un nom faux. Un nom lu dans une valeur sans type passe encore : `studio/api/README.md`. | fermé |
| 5 | **Des fautes que Roblox ne dit pas.** | **Fermé** : `studio note` les dit, `studio fix --write` corrige celles qui n'ont qu'une réponse. | fermé |
| 6 | **Aucun outil ne dit quel script coûte.** Tracy donne appels, temps propre et médiane. Ici, compter les instructions : le même nombre à chaque fois. | Joué : 160 000 tours de boucle par image, vitesse 10 / 10, et rien dans `play`. Seul le robot s'arrête, avec un autre motif. | `cout-scripts` |
| 7 | **Deux agents se gênent sans toucher la même chose**, et personne ne peut annuler son propre changement. | Joué : un arbre déplacé, puis un texte changé à la même révision : `CONFLICT`. `undo` rend le dernier changement, de qui que ce soit. | `ops-ensemble` |
| 8 | **Le protocole MCP de 2026 est refusé.** | **Fermé** : les deux protocoles, 2025 et 2026, `studio/mcp/README.md`. | fermé |
| 9 | **Les règles propres à un jeu ne sont regardées qu'à la fin.** Bones les contrôle à chaque pas. | Joué : un score à -50 pendant 0,2 s, et la partie passe. | `promesses` |
| 10 | **Un mouvement interrompu repart de zéro.** Un ressort garde sa vitesse. | Mesuré : invisible sur un bouton (2,89 px contre 2,47 à 60 images par seconde). Pas de kit, voir `kits/tests/ressort/README.md`. | fermé |

`api-roblox`, `ops-ensemble`, `mcp-nouveau` et `kit-ressort` ne touchent aucun fichier d'une autre tâche : elles peuvent partir ensemble. Les autres attendent une tâche qui tient leurs fichiers, écrite dans `needs`.

## Les dix écarts de la première lecture

| Écart | Aujourd'hui |
| --- | --- |
| 1 nom faux accepté | **fermé** : `studio api check`, appelé par `studio check`, et le simulateur |
| 2 point au lieu de deux-points | **fermé** : `appels-justes`, l'erreur donne aussi la ligne du Blood |
| 3 visite perdue après un arrêt du serveur | **fermé** : `kits/sauvegarde` reprend le verrou après `LoadSeconds` s'il n'a pas bougé. Joué : E3, sauvegarde gardée à 360 s |
| 4 le serveur voit le client | fermé, E4 |
| 5 tables des messages | fermé, E5 |
| 6 événements différés | `sim-fidele` |
| 7 aucune limite | E7 ouvert pour les messages ; 5 Mo se sauvent encore (joué à la main) ; un client ne lit plus la sauvegarde : `sim-fidele` |
| 8 MCP en Blood | **fermé** : les deux protocoles, 2025 et 2026, `studio/mcp/README.md` |
| 9 épreuves de conformité de Luau | fermé pour la lecture : `luau-entier` |
| 10 réduire un modèle sans dire l'erreur | fermé pour `sculta-blood make` : `outline_kept`. Pas revérifié pour `limit_tris` |

## La table des noms

`api.txt`, une ligne par nom. `class Part < FormFactorPart`, puis ses membres : `p` propriété et type, `m` méthode, `e` événement, `c` fonction à écrire, `f` fonction d'un type. Entre crochets :

| Mot | Sens |
| --- | --- |
| `readonly` | un jeu ne peut pas l'écrire |
| `closed` | fermé aux jeux : Roblox ou le Studio seulement |
| `shut` | lisible, mais un jeu ne peut pas l'écrire |
| `deprecated` | déconseillé |
| `yields` | fait attendre le script |
| `notcreatable`, `service` | pour une classe |

Une énumération tient sur une ligne, `NOM=NOMBRE`, et `!` marque un élément déconseillé. Source : [Roblox/creator-docs](https://github.com/Roblox/creator-docs), révision `589c6d42`, CC BY 4.0 ; seuls les noms, les types et les règles sont repris. Les 5090 membres de classes et les 3063 éléments d'énumération ont été comparés à un second lecteur (PyYAML) : aucune différence. Les types et les bibliothèques ne l'ont pas été.

`api-etat.txt` est mesuré : un jeu demande chaque nom au simulateur. Un nom connu ne prouve pas que son effet est juste. Pour les kits, seuls comptent les noms des classes qu'ils créent ou demandent ; un nom à nous qui s'écrit pareil peut s'y glisser.

## Lune comme témoin

Ses essais de types (MPL-2.0) joués dans notre simulateur, hors du dépôt : sur 25 fichiers de types, aucun ne passe en entier. Trois raisons, vérifiées dans la documentation de Roblox quand c'est possible :

- **Un mauvais type est accepté** : `Color3.new("red")`, `UDim2.new("", "")`, `NumberSequence.new()`. Lune le refuse ; la documentation ne dit pas ce que fait Roblox.
- **Il manque** : `Axes`, `Faces`, `Region3int16`, `Content.none`, `Color3.fromHex` à trois lettres, `debug.info`, `Instance:QueryDescendants`. Documentés.
- **Un décalage d'`UDim` reste à virgule** : `UDim.new(0, 4.5).Offset` rend 4,5 ; la documentation dit qu'il est gardé entier.

Des essais d'objets, dix passent ; beaucoup des autres demandent les fichiers de Lune ou ses propres ajouts, et ne disent rien de nous.

## Ce qui est déjà bon

- **Nos GLB.** cgltf lit et valide les 16 modèles du dépôt : aucun triangle plat, normales à 1, bornes exactes.
- **Le robot ne passe pas par un trou de souris.** Passage de 0, 0,2, 1 et 1,5 stud : refusé ; 3 : pris.
- **Statistiques, atlas, usure des matières, annulation d'un geste, contrôle d'un modèle** : DuckDB, Grafana, xatlas, Material Maker, Godot et Blockbench n'apportent rien dont un besoin soit montré ici.

## Limites

- Les règles de Roblox viennent de sa documentation. Aucun essai n'a été fait dans le vrai Roblox.
- Un dépôt « étudié » n'a pas été lu en entier : les fichiers et les lignes lus sont écrits, souvent le mode d'emploi et un ou deux fichiers. Une décision « rien à prendre » vaut pour cette lecture.
- Seuls bbox3d, cgltf et les essais de Lune ont été lancés, chacun dans un dossier à part.
- Blender, Jolt, wgpu-native et FFmpeg n'ont pas été construits : trop gros, ou sans carte graphique ici.
- Fichiers et lignes de `rustudio.blood` : révision `20881b5`. Ceux des dix idées : révision `2059ac4`.
