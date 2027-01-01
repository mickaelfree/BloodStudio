# vm : la machine Luau de `studio play`, en Blood

`build/bloodstudio-vm` lit la même entrée que `build/bloodstudio-luau` et rend la même sortie, avec les mêmes codes de fin.

```sh
bash tools/build-tools.sh vm
build/bloodstudio-vm --game < programme.luau          # une partie entière
build/bloodstudio-vm --check < programme.luau         # lit sans jouer
build/bloodstudio-vm --live --game < ordres           # le jeu reste en mémoire
```

## Le chemin d'un programme

| Fichier | Rôle |
| --- | --- |
| `main` | protocole, limites, ouverture des bibliothèques |
| `resolve`, `compile` | arbre de `studio/convert` → instructions de 8 octets |
| `words` | mêmes mots que l'officielle pour une erreur de lecture |
| `run`, `call`, `meta`, `error` | exécution, appels, métatables, erreurs et `pcall` |
| `value`, `table`, `number`, `gc` | valeurs, tables (même ordre de parcours), nombres écrits et lus, mémoire |
| `lib*` | bibliothèques ; `libm` : les maths du système |

Dans `run`, chaque `break` range d'abord `pc` : sinon la même instruction recommence sans fin.

## Ce qu'elle lit

Tout le Luau de la version officielle retenue ici : `@native` et les autres attributs, `const`, `type function`, `f<<T>>()`, mille niveaux l'un dans l'autre, 24 Mio. `convert.read_luau_to_run` lit pour jouer ; `convert.read_luau` lit pour convertir, et refuse encore ces écritures avec leur ligne : le script reste alors en Luau, et se joue.

Un octet qui n'est pas en UTF-8 se lit, dans un texte comme dans un commentaire ; l'officielle refuse alors tout le programme. Un octet zéro est refusé avec sa ligne.

Ne sont pas lus, comme dans l'officielle : `export local`, `export function`, `if local`, `class` et `5i`, encore à l'essai chez Luau.

## Un script sans fin

Il s'arrête après 30 s en tout, ou 10 s dans une même coroutine qui ne rend pas la main, comme chez Roblox. Code 124, puis l'endroit ; dans un jeu, c'est le script et sa ligne :

```
Luau: time limit exceeded
ServerScriptService/Main:121: this code runs for too long without task.wait, the play is stopped
```

Un appel long de la bibliothèque (`table.concat` d'une grande table, motif qui recule sans fin) compte aussi.

## Écarts connus

- Certains messages d'erreur de lecture ont d'autres mots ; le code de fin est le même. `const` changé plus haut qu'une autre erreur : c'est l'autre qui est dite.
- L'adresse d'un objet (`table: 0x…`) est toujours la même ici, et change à chaque fois dans l'officielle. L'ordre d'une table dont les clés sont des objets aussi.
- Le temps est compté à l'horloge, et non en temps de processeur (20 s).
- La limite de 640 Mio porte sur ce que le programme garde. Le processus peut en prendre le double, et le triple un instant quand une très grande table grandit ; l'officielle s'arrête à 640.
- `math.random` sans graine donne toujours la même suite.

## Preuve

`cd studio && blood test vm` compare les deux machines sur des programmes tirés au hasard avec graine, sur les jeux de `tests/sim`, sur chaque kit, sur les tricheurs de `kits/tests`, sur les jeux de `games/` et de `tests/game`, et sur `ux`, `robot`, `ui --film` et `vfx`, images comprises. Plus de graines : `blood test vm -k random --release --engine native --seeds 0:100`. Sans la machine officielle, ces tests écrivent `SKIPPED` : ce n'est pas une réussite. `syntax_tests` n'en a pas besoin.

Les deux temps s'affichent avec `--show-output`. Au 1er janvier 2027, commande entière, quatre cœurs occupés :

| Joué | Officielle | Ici |
| --- | --- | --- |
| 33 kits | 3,8 s | 3,7 s |
| 32 parties de `kits/tests` | 15,3 s | 17,5 s |
| 8 jeux entiers | 4,2 s | 4,9 s |
| `ux`, `robot`, `ui --film`, `vfx` d'un jeu | 9,0 s | 10,7 s |
| `robot` sur le plus gros jeu (ArenaQuest) | 22,9 s | 31,5 s |
