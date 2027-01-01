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

## Écarts connus

- Un programme de plus de 1 Mio, ou de plus de 200 niveaux, est refusé par `studio/convert`.
- `@native`, `type function`, `f<<T>>()` et `const` sont refusés pour la même raison.
- Certains messages d'erreur de lecture ont d'autres mots ; le code de fin est le même.
- L'adresse d'un objet (`table: 0x…`) est toujours la même ici, et change à chaque fois dans l'officielle. L'ordre d'une table dont les clés sont des objets aussi.
- Le temps est compté à l'horloge (3 s, 30 s avec `--game`), et non en temps de processeur (1 s, 20 s).
- `math.random` sans graine donne toujours la même suite.

## Preuve

`cd studio && blood test vm` compare les deux machines sur des programmes tirés au hasard avec graine, sur les jeux de `tests/sim` et sur tous les jeux et kits. Plus de graines : `blood test vm -k random --release --engine native --seeds 0:100`. Sans la machine officielle, le test écrit `SKIPPED` : ce n'est pas une réussite.
