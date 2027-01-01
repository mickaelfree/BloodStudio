# comportement : pourquoi ce personnage fait-il cela

```sh
bash tools/build-tools.sh comportement replay

studio comportement JEU                      # les conduites, et leurs fautes ; code 2 s'il y en a
studio comportement JEU PARTIE               # ce que chaque corps a fait
studio comportement JEU PARTIE --at 12.5     # à cet instant, et une image par corps (six au plus)
        --who NOM   --json   --to DOSSIER   --no-image
```

Les lignes et leurs mots : [`kits/comportement/README.md`](../../kits/comportement/README.md).

```
6.0 s  Lu · veilleur : attendre
 x 1  si voit un joueur à moins de 25 : attaquer
        non : voit un joueur à moins de 25 : un mur est entre eux
 x 2  si retient vu : chercher puis oublier vu
        non : retient vu : pas retenu
 > 3  sinon : attendre
```

Après une partie, trois choses de plus :

- **les lignes qui n'ont servi à personne**, toujours refusées (et pourquoi la dernière fois) ou jamais regardées (et la ligne qui passe avant) ;
- **les lignes qui ne vont jamais à leur fin** : leur condition devient fausse en route, il manque « jusqu'au bout » ;
- ce que le kit a refusé.

## Comment

Le jeu n'est jamais modifié. Une copie reçoit un script de plus (`witness.blood`), `bloodstudio-replay` la joue, et ce que ce script a dit est relu dans l'enregistrement. Les lignes sont lues par le kit lui-même : il n'y a pas deux lecteurs qui pourraient se contredire.

| Fichier | Rôle |
| --- | --- |
| `main.blood` | la commande, la copie, la partie |
| `witness.blood` | le script ajouté, et la lecture de ce qu'il dit |
| `say.blood` | texte, JSON, image |

## Ce que font les outils dont il s'inspire

Lus : LimboAI (MIT), révision `fb3ff80`, la liste de ses classes, leurs notices et son README ; Beehave (MIT), révision `fe58915`, la liste de ses nœuds et son README. L'idée seulement : aucune ligne n'en est copiée, et aucun des deux n'a été lancé ici.

| Ce que l'original sait faire | Utile à Roblox | Chez nous | Preuve (`kits/tests/comportement/play`) |
| --- | --- | --- | --- |
| `BTSequence`, `sequence` | oui | `puis` | `Garde`, `Marchand` |
| `BTDynamicSelector`, `selector_reactive` : tout redemandé, le premier possible | oui | l'ordre des lignes | toutes |
| `BTSelector` : continue ce qui est commencé | oui | `jusqu'au bout` | `Garde`, `Veilleur` ; son absence : `Coupe` |
| `BTDynamicSequence` : la condition est redemandée | oui | c'est la règle sans `jusqu'au bout` | `Coupe` |
| `BTProbabilitySelector`, `BTRandomSelector`, `selector_random` | oui | `au hasard :` et ses parts | `Poule`, `Divers` ; les parts ne sont pas mesurées |
| `BTRandomSequence` | rarement | non | |
| `BTParallel`, `simple_parallel` | oui | `et` | `Veilleur`, `Marchand` |
| `BTWait`, `BTRandomWait`, `BTDelay`, `delayer` | oui | `attendre 2`, `attendre 2 à 4` | `Poule`, `Mots` |
| `BTCooldown`, `cooldown` | oui | `repos 8` | `Loups`, `Mots` |
| `BTRepeat`, `repeater` | oui | `3 fois` | `Mots` |
| `BTRepeatUntilSuccess`, `BTRepeatUntilFailure`, `until_fail` | peu : une ligne possible est refaite tant qu'elle l'est | non | |
| `BTRunLimit`, `limiter` | oui | pas de mot à lui : `repos 100000` | |
| `BTTimeLimit`, `time_limiter` | oui | `au plus 5` | `Veilleur` |
| `BTInvert`, `inverter` | oui | `pas` | `Mots` |
| `BTAlwaysFail`, `BTAlwaysSucceed`, `BTFail` | non : ils réparent un arbre ; ici une ligne qui échoue laisse la suivante | | |
| `BTSubtree` | oui | `faire` | `Divers` |
| `BTNewScope` | non : deux conduites qui partagent une mémoire l'ont par `groupe` | | |
| `Blackboard`, `BTSetVar`, `blackboard_has`, `blackboard_erase` | oui | `retenir`, `retient`, `oublier`, pour un temps ou pour toujours | `Veilleur` |
| le même partagé par plusieurs | oui | `groupe retenir`, `groupe retient` | `Mots` |
| `BTCheckVar`, `blackboard_compare` : comparer des nombres retenus | parfois | non : un mot du jeu (`condition`) | |
| `BTForEach` | non : une ligne par corps suffit | | |
| `BTAction`, `BTCondition` à soi, `BTCallMethod` | oui | `Comportement.action`, `Comportement.condition` | `Marchand`, `Places` |
| `BTPlayAnimation`, `BTAwaitAnimation` | oui | non : les corps sont dessinés par `ennemis` ; un mot du jeu peut le faire | |
| débogueur visuel, `BehaviorTreeView` | oui | `--at`, en texte et en image, et la raison de chaque refus | `comportement_tests.blood` |
| mesure du coût | oui | `studio play JEU --count` | `comportement_tests.blood` |
| `LimboHSM`, machine à états | non : `retenir` et `faire` suffisent à ces conduites | | |
| éditeur de nœuds à la souris | non : dix lignes se lisent mieux et se donnent à une IA | | |

Chez nous seulement : les lignes qui n'ont servi à personne, et celles que leur propre condition coupe avant la fin.

## Limites

- La partie jouée a un script de plus : ses corps font la même chose, mais un jeu qui compte ses propres scripts le verrait.
- Les changements sont exacts ; ce que vaut une ligne est compté cinq fois par seconde.
- La raison d'une ligne est celle de l'instant demandé, relue alors : un joueur a pu bouger depuis la dernière décision du corps, d'un cinquième de seconde au plus, une demi-seconde dans une foule.
