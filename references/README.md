# Ce que les autres font mieux

55 dépôts et 20 fichiers de Rustudio, tous ouverts, pour savoir quoi améliorer ici. Rien n'en est installé, lancé par le studio ni copié dans le produit.

- `projets.blood` : une fiche par dépôt, avec la révision, la licence, ce qui a été lu, la décision, l'état, ce qui a été vu et ce qui reste.
- `rustudio.blood` : les 20 fichiers, ce que nous avons à la place, l'état, et l'épreuve à écrire.
- `essais.blood` : les écarts qui se montrent dans un petit jeu.
- `api.txt` : toutes les classes, tous les types et toutes les énumérations de Roblox.
- `api-etat.txt` : ce que le simulateur en connaît, et ce que nos kits emploient.
- `taches/` : les tâches prêtes. Pour en prendre une : `cp references/taches/ID.task swarm/tasks/`. Celles qui y sont déjà sont parties.

```sh
cd references && blood check && blood test            # refuse une décision sans révision, licence, lecture ou preuve, et un état sans rien de vu
blood build --release references.main --opt 2 -o ../build/references && cd ..
build/references                                      # le registre
build/references essais                               # l'état de chaque écart jouable ; `essais E12` : un seul
build/references etat                                 # refait api-etat.txt, après un changement du simulateur ou d'un kit
build/references api DOSSIER                          # refait api.txt depuis une copie de Roblox/creator-docs
```

**Joué** : montré par un vrai essai. **Lu** : vu dans le code, pas encore essayé.

## L'état, le 1er janvier 2027

Les mots de `docs/MISSION.md`, section 7. Tout a été vu sur processeur et dans le simulateur, rien dans le vrai Roblox. Chaque ligne a été jouée, ou lue quand elle le dit, puis attaquée par quelqu'un qui cherchait à la démentir ; ses corrections sont dans le registre.

| | 55 dépôts | 20 fichiers de Rustudio |
| --- | --- | --- |
| Vérifiée | 19 | 0 |
| Partielle | 20 | 16 |
| Échec reproduit | 6 | 4 |
| Bloquée par prérequis | 2 | 0 |
| Non testée | 8 | 0 |

La décision (adopté, étudié, écarté…) et l'état sont deux choses : une idée écartée peut avoir été mesurée.

## Un essai ne se ferme plus tout seul

Un essai disait « fermé » dès qu'**une** de ses lignes manquait. E5 en a deux : les noms perdus dans une liste ont été corrigés, les clés en nombre non, et il disait « fermé ». E4, E7, E8, E10 et E11 avaient le même défaut, et un script arrêté en route fermait tout. Maintenant :

- chaque écart dit ce qui s'écrit quand il est là **et** quand il n'y est plus ; il n'est fermé que si la seconde phrase est lue ;
- `ouvert en partie, 1 sur 2` quand il en reste ;
- `pas joué`, et un code d'erreur, quand une phrase manque. Sans `build/studio`, l'outil le dit au lieu de se taire.

Rejoués ainsi : E1, E2, E3, E4, E7, E9, E10, E11 et E19 fermés ; E5 ouvert en partie ; E8 et E12 à E18 ouverts.

## Les idées neuves

Trouvées en relisant les dépôts « rien à prendre », « pas commencé » et « différé », ou dans les corrections.

| Idée | D'après | Preuve | Tâche |
| --- | --- | --- | --- |
| **Planter des fautes dans un jeu, et compter celles que ses parties voient.** | Bones | 120 fautes dans RoyaumeMine : 28 vues, 92 manquées, sans trier celles qui n'ont pas d'effet. E14 : la série du cadeau du jour ne grandit plus, tout passe. | `fautes-plantees` |
| **Ce qui s'accumule.** | Godot | E12 : dix pièces de plus par seconde, jamais retirées ; aucun défaut, vitesse 10/10. | `robot-dehors` |
| **Une panne de sauvegarde.** | OpenTelemetry Collector | E13 : une lecture ratée efface tout ; « 0 grave ». | `robot-dehors` |
| **La largeur d'un corps.** | Recast | E15 : un trou d'un stud, passé ou refusé selon sa place. | `robot-largeur` |
| **Tous les noms d'un objet.** | Rerun | E16 : la partie touche `Rocher1`, `replay` ne le connaît pas. | `partie-nommee` |
| **Une image de hauteurs.** | Basalt | E17 : « n'est pas compris ». | `relief-image` |
| **La note de chaque version.** | Grafana | Lu : `studio.versions` demande une note que le tableau ne montre pas. | `version-notee` |

`fautes-plantees`, `partie-nommee` et `version-notee` ne dépendent de rien. Les autres attendent la tâche écrite dans `needs`.

Sans tâche, pour qui tient déjà les fichiers : nos outils MCP n'ont pas `idempotentHint`, qui dit à un client ce qu'il peut refaire après une coupure (Dracula) ; `calque image`, pour partir de la photo du propriétaire, est refusé par `studio texture` (Material Maker).

Relues contre le registre : `kit-tir`, `jeu-pret`, `armurerie`, `effets-importes`, `heros` et `memoire-jeu` viennent des vidéos du propriétaire. Seules `armurerie` et `heros` touchent une ligne d'ici, celle de Platelet (partir d'une image modèle), et en partie.

## Ce qui a bougé depuis

47 des 55 dépôts sont encore à la révision écrite. Les huit autres ont été relus par leurs titres de commits, et par le journal de version pour Blood ; **aucun ne change une décision**.

- **Blood 0.0.30** est sortie le 31 décembre : aucun nom public changé, rien dont nous ayons besoin, une règle d'emprunt plus stricte. On reste en 0.0.29.
- **Bloodshot** : ciel de nuit, nuages et leurs ombres. À voir le jour où il sera construit.
- BloodDB, OpenCode, Blender, FFmpeg, libgit2 et SQLite : des corrections sans rapport avec nos idées.

## Les dix premières idées

| | Idée | Aujourd'hui |
| --- | --- | --- |
| 1 | Un jeu déjà fait reçoit la correction d'un kit | fait : `studio add --update` ; mélanger les lignes d'un même fichier : `kits-fusion` |
| 2 | Une pièce libre tombe | **ouvert**, E8 : `chute`. bbox3d, tout en Blood, construit en 4,7 s ; 1000 pièces pendant deux secondes en 0,14 s |
| 3 | Deux mouvements sur la même propriété | fermé, E9 |
| 4 | Un nom faux passe partout | fermé, E1. Une mauvaise valeur : `api-types` |
| 5 | Des fautes que Roblox ne dit pas | fermé : `studio note`, `studio fix` |
| 6 | Quel script coûte | fermé : `studio play --count` |
| 7 | Deux agents se gênent | fermé : `change --by`, `undo --by` |
| 8 | Le protocole MCP de 2026 | fermé : `studio/mcp/README.md` |
| 9 | Les promesses d'un jeu | **ouvert**, E18 : `promesses` |
| 10 | Un mouvement interrompu repart de zéro | mesuré, invisible sur un bouton (2,89 px contre 2,47) : pas de kit |

## Les dix écarts de la première lecture

| Écart | Aujourd'hui |
| --- | --- |
| 1 nom faux accepté | **fermé** : `studio api check`, appelé par `studio check`, et le simulateur |
| 2 point au lieu de deux-points | **fermé** : `appels-justes`, l'erreur donne aussi la ligne du Blood |
| 3 visite perdue après un arrêt du serveur | **fermé** : `kits/sauvegarde` reprend le verrou après `LoadSeconds` s'il n'a pas bougé. Joué : E3, sauvegarde gardée à 360 s |
| 4 le serveur voit le client | fermé, E4, trois écarts sur trois |
| 5 tables des messages | **ouvert en partie**, E5 : une clé en nombre hors d'une liste reste un nombre. Rustudio la change en texte ; la documentation de Roblox n'en dit rien. `moteur-fidele` |
| 6 événements différés | fait, sauf une place en mode `Server` : `moteur-fidele` |
| 7 aucune limite | fermé, E7, trois écarts sur trois ; une sauvegarde de plus de 4 Mio est refusée (`studio/sim/README.md`, pas rejoué ici) |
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

Ses essais de types (MPL-2.0) joués dans notre simulateur, hors du dépôt : sur 25 fichiers de types, aucun ne passait en entier (pas rejoués depuis). Trois raisons, vérifiées dans la documentation de Roblox quand c'est possible :

- **Un mauvais type était accepté** : `Color3.new("red")`, `NumberSequence.new()`. Fermé, E10. Lune le refuse ; la documentation ne dit pas ce que fait Roblox.
- **Il manquait** des noms. `Axes`, `Faces`, `Color3.fromHex` à trois lettres, `debug.info` et `QueryDescendants` sont là (E11) ; `Region3int16` et `Content.none` manquent encore.
- **Un décalage d'`UDim` reste à virgule** : `UDim.new(0, 4.5).Offset` rend 4,5 ; la documentation dit qu'il est gardé entier. Ouvert, `moteur-fidele`.

Des essais d'objets, dix passent ; beaucoup des autres demandent les fichiers de Lune ou ses propres ajouts, et ne disent rien de nous.

## Ce qui est déjà bon

- **Nos GLB.** cgltf lit et valide les 16 modèles du dépôt : aucun triangle plat, normales à 1, bornes exactes.
- **Atlas, usure des matières, annulation d'un geste, contrôle d'un modèle** : xatlas, Material Maker, Godot et Blockbench n'y ajoutent rien dont un besoin soit montré ici.

## Limites

- Les règles de Roblox viennent de sa documentation. Aucun essai n'a été fait dans le vrai Roblox.
- Un dépôt « étudié » n'a pas été lu en entier : les fichiers et les lignes lus sont écrits, souvent le mode d'emploi et un ou deux fichiers. Une décision « rien à prendre » vaut pour cette lecture.
- Seuls bbox3d, cgltf et les essais de Lune ont été lancés, chacun dans un dossier à part.
- Blender, Jolt, wgpu-native et FFmpeg n'ont pas été construits : trop gros, ou sans carte graphique ici.
- Fichiers et lignes cités : révision `851c22e`.
- L'inspecteur MCP n'a pas été lancé : il installe des paquets Node, et cette tâche n'installe rien. La commande est dans sa fiche.
