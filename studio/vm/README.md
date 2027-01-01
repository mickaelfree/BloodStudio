# vm : la machine Luau de `studio play`, en Blood

`build/bloodstudio-vm` lit la même entrée que `build/bloodstudio-luau` et rend la même sortie, avec les mêmes codes de fin.

```sh
bash tools/build-tools.sh vm
build/bloodstudio-vm --game < programme.luau          # une partie entière
build/bloodstudio-vm --check < programme.luau         # lit sans jouer
build/bloodstudio-vm --live --game < ordres           # le jeu reste en mémoire
build/bloodstudio-vm --count COMPTE --game < programme.luau   # et ce que coûte chaque fonction
build/bloodstudio-vm --costs COMPTE [COMBIEN]         # lire ce compte
build/bloodstudio-vm --costs AVANT APRES [COMBIEN]    # ce qui a changé, la plus grosse hausse d'abord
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
| `meter`, `costs` | `--count` : compter ; `--costs` : lire et comparer |

Dans `run`, chaque `break` range d'abord `pc` : sinon la même instruction recommence sans fin.

Dans `run`, trois choses tiennent la vitesse. Un appel, un retour et une métaméthode changent de fonction sans sortir de la boucle. Une instruction ne lit que ses propres champs. Une case de table fait 32 octets et une table 64, pour tenir dans les lignes du cache. Les moments où la mémoire est ramassée ne doivent pas bouger : les numéros des objets, donc `table: 0x…`, en dépendent. C'est pourquoi `weight` compte toujours 40 octets par case.

Essayé et laissé : réunir deux instructions en une, sortir tous les cas rares dans une fonction, `--lto`, `--opt 3`. Rien de mesurable, ou plus lent.

## Combien coûte un script

`--count` compte les instructions, jamais le temps : deux fois la même partie donnent le même fichier, octet pour octet, sur tous les ordinateurs. La réponse de la partie ne change pas. Sans `--count`, aucune instruction n'est ajoutée.

Le fichier est du texte, des champs entre des tabulations : le nombre d'images, la limite supposée d'un téléphone (`telephone`), puis `jeu`, les `script`, les `fonction`, le `moteur` (le simulateur) et la `machine` (chaque sorte d'instruction). Les champs d'une ligne :

`sorte, script, fonction, ligne, appels, propre, appelées, simulateur, démarrage, image la plus lourde, son numéro, image du milieu, images actives, ligne la plus lourde, son nombre`

- **propre** : ce que la fonction fait elle-même. **appelées** : les fonctions du jeu qu'elle appelle. **simulateur** : le moteur de Roblox écrit en Luau ici ; dans Roblox c'est du C++, ce nombre ne dit donc rien du vrai jeu.
- Une image dure un trentième de seconde de la partie. Son coût est propre + appelées. Le démarrage (avant la première image, et elle) est à part. L'image du milieu est prise parmi celles où la fonction travaille.
- Une fonction lancée par `task.spawn` ou un signal est comptée seule, pas chez celle qui la lance.
- Un appel de la bibliothèque (`table.sort`, `string.rep`) compte pour une instruction, même s'il est long.
- Une partie que l'horloge arrête, ou un jeu en mémoire qui échoue, n'a pas de compte : le fichier est vide.
- Les noms viennent du Luau : `M.run`, `dehors > dedans`, `x:Connect(…)`. Une comparaison suit le script et le nom, pas la ligne. Comparer deux comptes de la même version de la machine : changer `COUNT_HEAD` quand le compilateur change.

### La limite d'un téléphone est une supposition

Mesuré le 1er janvier 2027 sur un cœur de serveur : l'officielle fait 187 millions de ces instructions par seconde sur 24 parties de `kits/tests` (de 159 à 242), 167 sur CoinRush et ArenaQuest. Supposé, jamais mesuré : un téléphone va cinq fois moins vite, et les scripts ont 3 ms par image de Roblox, donc 6 ms pour une image d'ici. Cela fait 200 000 instructions. À refaire le jour où un vrai téléphone est mesuré.

À ce compte, ArenaQuest joué par le robot fait 1 200 instructions dans l'image du milieu et 58 000 au pire ; la plus lourde des 268 parties de `kits/tests`, 348 000 une seule fois : un à-coup, pas un jeu lourd.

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
- Les petits tampons des tables mortes attendent la table suivante : jusqu'à 100 Mio de plus dans le pire cas (ArenaQuest : 44 Mio au lieu de 33).
- La limite de 640 Mio porte sur ce que le programme garde. Le processus peut en prendre le double, et le triple un instant quand une très grande table grandit ; l'officielle s'arrête à 640.
- `math.random` sans graine donne toujours la même suite.

## Preuve

`cd studio && blood test vm` compare les deux machines sur des programmes tirés au hasard avec graine, sur les jeux de `tests/sim`, sur chaque kit, sur les tricheurs de `kits/tests`, sur les jeux de `games/` et de `tests/game`, et sur `ux`, `robot`, `ui --film` et `vfx`, images comprises. Plus de graines : `blood test vm -k random --release --engine native --seeds 0:100`. Sans la machine officielle, ces tests écrivent `SKIPPED` : ce n'est pas une réussite. `syntax_tests` n'en a pas besoin.

Les deux temps s'affichent avec `--show-output`. Au 1er janvier 2027, commande entière, quatre cœurs occupés ; la dernière ligne, seule sur la machine, deux fois de suite. « Avant » : la même ligne avant le travail sur la vitesse.

| Joué | Officielle | Ici |
| --- | --- | --- |
| 33 kits | 4,3 s | 4,3 s |
| 32 parties de `kits/tests` | 24,7 s | 27,1 s |
| 8 jeux entiers | 4,4 s | 4,8 s |
| `ux`, `robot`, `ui --film`, `vfx` d'un jeu | 6,1 s | 6,9 s |
| `robot` sur le plus gros jeu (ArenaQuest) | 19,3 s | 21,4 s (avant : 28,7 s) |
