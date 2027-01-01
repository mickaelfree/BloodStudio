# Ce que les autres font mieux

55 dépôts, 20 fichiers de Rustudio et 50 outils ouverts trouvés depuis, pour savoir quoi améliorer ici. Rien n'en est installé, lancé par le studio ni copié dans le produit.

- **[`GAINS.md`](GAINS.md)** : ce qui manque le plus, par gain de temps. À lire en premier.
- **[`VITESSE.md`](VITESSE.md)** : ce qu'on fait plus vite dans Godot, Unity, Unreal, Blender, Blockbench et Material Maker, compté en gestes.
- `correctifs/` : deux corrections prêtes pour des dossiers tenus par d'autres ; `git apply references/correctifs/attente-et-find.patch`.
- `taches/` : les tâches prêtes et pas encore ouvertes. Pour en prendre une : `cp references/taches/ID.task swarm/tasks/`.
- `projets.blood` : une fiche par dépôt de la mission : révision, licence, ce qui a été lu, l'état, ce qui a été vu, et **ce que perd quelqu'un qui fait un jeu Roblox avec cet outil en passant chez nous**.
- `rustudio.blood` : les 20 fichiers, ce que nous avons à la place, l'état, et l'épreuve à écrire.
- `candidats.blood` : les 50 autres, dix gardés.
- `essais.blood` : les écarts qui se montrent dans un petit jeu.
- `api.txt` : toutes les classes, tous les types et toutes les énumérations de Roblox. `api-etat.txt` : ce que le simulateur en connaît, et ce que nos kits emploient.

```sh
cd references && blood check && blood test            # refuse une décision sans révision, licence, lecture ou preuve, et un état sans rien de vu
blood build --release references.main --opt 2 -o ../build/references && cd ..
build/references                                      # le registre
build/references candidats                            # les outils trouvés depuis
build/references essais                               # l'état de chaque écart jouable, 5 à 10 min ; `essais E18` : un seul
build/references etat                                 # refait api-etat.txt, après un changement du simulateur ou d'un kit
build/references api DOSSIER                          # refait api.txt depuis une copie de Roblox/creator-docs
```

**Joué** : montré par un vrai essai. **Lu** : vu dans le code ou un mode d'emploi, pas essayé.

## L'état, le 1er janvier 2027, après la réunion de trente branches

Les mots de `docs/MISSION.md`, section 7. Tout a été vu sur processeur et dans le simulateur, rien dans le vrai Roblox. Entre parenthèses, l'état du matin.

| | 55 dépôts | 20 fichiers de Rustudio |
| --- | --- | --- |
| Vérifiée | 31 (21) | 11 (0) |
| Partielle | 18 (18) | 6 (16) |
| Échec reproduit | 1 (6) | 3 (4) |
| Bloquée par prérequis | 2 (2) | 0 (0) |
| Non testée | 3 (8) | 0 (0) |

Chaque ligne qui n'était pas « Vérifiée » a été reprise ; sa fiche dit ce qui a été joué et ce qui n'a été que lu. **Les lignes passées à « Vérifiée » n'ont pas encore été attaquées par quelqu'un d'autre** : seul leur auteur a essayé de les démentir. Des 21 « Vérifiée » du matin, 20 n'ont pas été rejouées ; la vingt et unième, Rojo, redevient « Partielle » : rien ne sert un jeu à Roblox Studio ouvert.

Les témoins lancés hors du dépôt : l'inspecteur MCP 2.21.0 et OpenCode 1.19.6 parlent à `build/studio mcp` ; les fichiers de conformité de Luau.

## Deux défauts trouvés en rejouant

Corrigés ensemble, avec leurs épreuves, dans `correctifs/attente-et-find.patch` ; une fois appliqué, E20 se ferme.

- **Une promesse dite tenue sans être regardée** (E20, ouvert). `join Ana`, `always stat Ana Coins >= 0`, `wait 4` : la partie s'arrête à 1,5 s, `passed`, alors que le score vaut -50 à 2 s. L'attente de la dernière ligne n'est jamais jouée ; une ligne `expect-stat` après elle montre la faute. `studio/sim/sim.blood`, fin de `parse` : le temps de la dernière ligne n'est donné à personne. Aucune partie du dépôt ne finit ainsi.
- **La machine Luau en Blood s'arrête net** : `table.find({[2147483647] = 1}, 2, 2147483647)` rend `nil` dans l'officielle, `blood trap: integer_overflow` chez nous. `studio/vm/lib_table.blood:129` : sortir de la boucle au dernier entier. Trouvé par les fichiers de conformité d'un Luau plus récent.

## Les essais

Un écart dit ce qui s'écrit quand il est là **et** quand il n'y est plus ; il n'est fermé que si la seconde phrase est lue. `pas joué`, et un code d'erreur, quand une phrase manque.

Rejoués : E1 à E5, E7 à E13 et E15 à E19 fermés. Ouverts : E14 (la faute plantée dans le cadeau du jour passe encore dans les parties faites par la fiche ; `studio fautes` sait maintenant la compter) et E20. E12 demande près de quatre minutes : le robot répond juste, mais en plus de deux minutes sur un jeu de trois objets (`robot-vite`).

## Ce qui a bougé depuis

43 des 55 dépôts sont encore à la révision écrite. Onze ont été relus par leurs derniers titres de commits, douze au plus par dépôt ; **aucun ne change une décision**. Le douzième est `Roblox/creator-docs` : `api.txt`, refait à sa nouvelle révision, est le même à l'octet.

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

Une énumération tient sur une ligne, `NOM=NOMBRE`, et `!` marque un élément déconseillé. Source : [Roblox/creator-docs](https://github.com/Roblox/creator-docs), révision `589c6d42`, et le même à `5ed90bf4`, CC BY 4.0 ; seuls les noms, les types et les règles sont repris. Les 5090 membres de classes et les 3063 éléments d'énumération ont été comparés à un second lecteur (PyYAML) : aucune différence. Les types et les bibliothèques ne l'ont pas été.

`api-etat.txt` est mesuré : un jeu demande chaque nom au simulateur. Un nom connu ne prouve pas que son effet est juste. Pour les kits, seuls comptent les noms des classes qu'ils créent ou demandent ; un nom à nous qui s'écrit pareil peut s'y glisser.

## Limites

- Les règles de Roblox viennent de sa documentation. Aucun essai n'a été fait dans le vrai Roblox.
- Un dépôt « étudié » n'a pas été lu en entier : les fichiers et les lignes lus sont écrits. Pour les 50 candidats, c'est le plus souvent le sommaire seul ; leur code est à lire par qui prend la tâche.
- « Ce que perd quelqu'un » est jugé d'après le sommaire de fonctions de chaque outil, pas d'après un jeu refait avec lui.
- Blender, Jolt, wgpu-native et FFmpeg n'ont pas été construits : trop gros, ou sans carte graphique ici.
