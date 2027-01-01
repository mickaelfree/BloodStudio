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

Une fonction de la bibliothèque gardée dans une variable (`local rawType = type`) passe par le même chemin court que `type` écrit tel quel : c'est ce qui a le plus compté pour les jeux.

Essayé et laissé : réunir `x * y + z` en une instruction, sortir tous les cas rares dans une fonction, copier les nombres en deux parties, suivre la chaîne d'une table hors de la boucle, `--opt 3`. Rien de mesurable, ou plus lent.

Réglages du compilateur, mesurés et non branchés : `--lto thin` gagne 1,7 %, un profil (`--pgo`) 4,3 %. Le profil demande `libclang-rt-18-dev` et `llvm-profdata`.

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

## Les 58 fichiers de conformité de Luau

`conformance_tests` joue `tests/conformance` de `luau-lang/luau` 0.745 (MIT), la version de l'officielle retenue ici, sur les deux machines. Ils ne sont pas dans ce dépôt : il les cherche dans `BLOODSTUDIO_CONFORMANCE` ou `~/.blood-studio/luau-conformance`, sinon il écrit `SKIPPED`.

Au 1er janvier 2027, les 58 disent la même chose sur les deux machines. 51 sont joués : 3 871 instructions de premier niveau, 142 097 `assert`. Ces fichiers ont trouvé quatre fautes, corrigées ici : `a == a` n'appelait pas `__eq`, `"\u{D800}"` était refusé, `\z` en fin de ligne perdait les octets qui suivent, et la ligne d'une erreur après `end)()` était celle du début. `method_tests` les garde.

Voulu différent de Luau seul, et pareil dans l'officielle de ce dépôt :

- 7 fichiers ne se lisent pas : `classes`, `iflocal`, `whilelocal`, `integers`, `integers_regspill`, `native_integer_spills`, `jit_inliner`. Ils emploient `class`, `if local`, `while local` ou `5i`, encore à l'essai chez Luau et absents de Roblox.
- 495 instructions sont retirées parce qu'elles s'arrêtent sur ce que les deux machines n'ont pas : `loadstring`, `getfenv`, `setfenv`, `os`, `debug`, `collectgarbage` et les fonctions du programme d'essai de Luau (`makelud`, `resumeerror`, `breakpoint`…). Un jeu d'ici n'en a pas besoin : `studio/sim` donne les siennes. Ce qui dépend d'une variable ainsi perdue échoue pareil sur les deux : 339 `assert`.
- Les boucles de `gc` qui attendent un vrai `collectgarbage` sont retirées d'avance : elles ne finiraient pas.

## Preuve

`cd studio && blood test vm` compare les deux machines sur des programmes tirés au hasard avec graine, sur les jeux de `tests/sim`, sur chaque kit, sur les tricheurs de `kits/tests`, sur les jeux de `games/` et de `tests/game`, et sur `ux`, `robot`, `ui --film` et `vfx`, images comprises. Plus de graines : `blood test vm -k random --release --engine native --seeds 0:100`. Sans la machine officielle, ces tests écrivent `SKIPPED` : ce n'est pas une réussite. `syntax_tests` n'en a pas besoin.

Les deux temps s'affichent avec `--show-output`. Au 1er janvier 2027, la plus longue partie de chacun de 24 jeux (18 de `kits/tests`, 6 de `tests/game`), un seul cœur, le meilleur de trois essais, temps de processeur :

| | Officielle | Ici | Écart |
| --- | --- | --- | --- |
| Avant | 6,8 s | 7,8 s | 14 % |
| Maintenant | 6,5 s | 6,8 s | 5 % |
| Avec `--lto thin` | 6,6 s | 6,8 s | 2,9 % |
| Avec un profil | 6,6 s | 6,6 s | 0,2 % |

Sur ce seul travail, elle n'est donc pas encore aussi rapide que l'officielle. Sur les commandes entières, l'écart disparaît dans le bruit : `studio robot` sur ArenaQuest prend 21 à 22 s avec l'une comme avec l'autre, les kits 5,2 s avec l'officielle et 4,9 s ici. Lire un programme prend ici un peu moins de temps.

Deux cents coroutines peuvent attendre l'une dans l'autre : dans la version de mise au point, `run` prend 28 Kio de pile à chaque fois, sur 8 Mio. L'agrandir arrête `blood test vm`.

## `Raycast`

`ray_tests` compare `workspace:Raycast` (`studio/sim/existing_classes.blood`) à un calcul qui regarde toutes les pièces, au bit près, pour le serveur et pour un joueur, pendant que le monde change.
