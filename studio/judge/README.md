# Juger un jeu

```
build/studio note JEU [--json]                 une note sur 100, et chaque point perdu : pourquoi, où, quelle commande
build/studio next JEU [--json]                 la seule action la plus utile, avec sa commande
build/studio fix JEU [--write] [--json]        corrige ce qui est sûr ; n'écrit qu'avec --write
build/studio cost JEU [--session JOURNAL.jsonl] [--json]   tokens et appels écrits par la session, sinon « inconnus »
build/studio proof judge                       les épreuves ; `blood test judge` lance aussi les vrais programmes de build/
```

Tout se passe sur une copie : `note` et `next` n'écrivent rien dans le jeu. Même jeu, même note.

## La note

| Sujet | Points | Ce qui en coûte |
| --- | --- | --- |
| boucle | 30 | aucun script, erreur de script, partie absente, qui échoue ou qui ne contrôle rien, aucun but écrit au début, défauts du robot (15 au plus ; les 30 s'il n'y a rien à faire) |
| UX | 20 | les défauts de `studio ux`, un seul compte par sorte ; aucun écran |
| beauté | 15 | carte vide ou d'une seule sorte d'objets, modèle jamais posé |
| sons | 10 | aucun son, son muet ou que rien ne joue |
| vitesse | 10 | plus de 5 000, 10 000 ou 20 000 blocs |
| oublis | 15 | icône, miniature, partie d'une image qui n'existe pas, texte d'essai, réglage d'un kit qui ne va pas avec la carte ou les mots du jeu, deux langues, fautes que Roblox ne dit pas |

- Un jeu qui ne se construit pas a 0 : rien d'autre ne se mesure.
- Un jeu qui s'arrête au démarrage a 0 aussi : personne n'y entre.
- Un outil **absent** est dit dans `regarder`, sans point : deux notes ne se comparent que si `robot` est pareil. Un outil **arrêté** en route coûte tout ce qu'il aurait pu enlever (robot 15, écrans 20) : s'arrêter ne fait jamais monter la note.
- Une partie prouve le jeu quand elle agit (`touch`, `click`, `key`…) ou lit un score, un texte, une ligne. Un bloc présent dès le début ne prouve rien. Si le robot n'a rien vu à faire, seule une partie qui agit compte.
- `gain` est ce que l'action seule rend : ajouter le kit sons ne rend pas les points des fichiers à envoyer.
- Les limites (blocs, nombre d'objets pour un sol, prix des défauts) sont des valeurs de départ. De vrais joueurs ne les ont pas confirmées, et la note ne dit pas si le jeu est amusant.

## Les fautes que Roblox ne dit pas

Le script tourne et fait autre chose. Idée de selene (MPL-2.0), sans son code. Chaque faute a son fichier, sa ligne et sa correction ; la première de chaque sorte coûte, les autres sont dites.

| Code | Faute | Points | `fix` l'écrit quand |
| --- | --- | --- | --- |
| `muette.couleur` | `Color3.new` avec un nombre écrit plus grand que 1 | 3 | trois entiers de 0 à 255, aucun 1, un au moins passe 10 : `fromRGB` |
| `muette.taille` | `UDim2.new` à deux nombres | 3 | `(1, 1)` : `fromScale` ; `(200, 50)` : `fromOffset` ; pas `(1, 50)` |
| `muette.boucle` | `for i = #t, 1 do`, `for i in 10..=1` | 3 | Luau et Blood exact : le pas `-1` |
| `muette.table` | `t == {}` : toujours faux | 3 | jamais : `next(t)` s'arrête si `t` est vide de valeur |
| `muette.attente` | `wait`, `spawn`, `delay` | 1 | `wait(n)` et `delay(n, fonction sans paramètre)`, n écrit, au moins 1/30 s |
| `muette.nom` | nom déconseillé de `references/api.txt` | 1 | seule la casse change : `findFirstChild` → `FindFirstChild` |

- Une valeur calculée ne se juge pas. Un nom que le script déclare est le sien. `1, 0` est une boucle vide voulue ; `UDim2.new(0.5, 0)` donne déjà ce qu'il dit.
- Un nom déconseillé n'est dit que si la classe est sûre : `Instance.new`, `GetService`, un type écrit, ou une suite de membres connus depuis là. `x:findFirstChild()` sans type ne dit rien.
- Blood exact, ancien Blood et Luau passent par l'arbre de `studio/convert`. Une correction est faite deux fois, dans le texte et dans l'arbre : si les deux programmes diffèrent, rien n'est écrit. Les textes et les commentaires ne changent pas.
- Un fichier de kit resté comme donné ne coûte rien : il est dans `regarder`.
- Les noms viennent de `old_names.blood`, fait de `references/api.txt` ; une épreuve les compare. À refaire quand `api.txt` change : `build/bloodstudio-judge names references/api.txt > NOUVEAU`, puis mettre NOUVEAU à la place de `old_names.blood`.

## Les corrections

`fix` corrige les fautes ci-dessus qui n'ont qu'une réponse. Il change aussi les images et vidéos d'une partie qui n'existe pas, s'il n'y a rien à choisir (un seul nom perdu, une seule partie du jeu), les écrans avec `studio ux --fix`, et les textes trop petits pour une télé. Chaque correction est jouée sur la copie. Elle est annulée si la note baisse, si une partie ne passe plus, si un défaut d'écran nouveau ou plus grave apparaît, ou si elle ne change rien. Le reste est montré avec sa commande, jamais avec `fix` lui-même.

Les commandes de `next` n'écrivent jamais sur un fichier du jeu : si `ui/But.ui` existe, elles font `ui/But2.ui`. Hors de la racine du dépôt, elles donnent le chemin entier du studio.

Un jeu avec beaucoup de menus prend une minute : chaque écran est rejoué sur six appareils.

## Limites

- Un but est une phrase de deux mots, ou de quatre signes japonais, chinois ou thaïs, hors bouton, ou un compte comme « 2 / 5 », même sur un bouton. Son sens n'est pas lu : « Bienvenue ici » compte.
- La carte se compte dans `maps/`. Les blocs de même nom, au numéro près, sont d'une seule sorte. Pour un jeu existant, seul le nombre de blocs est regardé.
- Un son est bon s'il a un numéro et si le jeu le joue ; la recherche se fait dans le texte du code. Personne n'a vérifié ici que Roblox le joue.
- `cost` additionne toute la session du journal, même si elle a fait autre chose que ce jeu.

| Fichier | Rôle |
| --- | --- |
| `model.blood` | ce qui est su d'un jeu, les points, la lecture des réglages |
| `gather.blood` | copier, construire, jouer, lire |
| `rules.blood` | ce qui coûte des points |
| `fix.blood` `ui_file.blood` | les corrections |
| `silent.blood` `mend.blood` | les fautes que Roblox ne dit pas, et leur correction |
| `names.blood` `old_names.blood` | les noms déconseillés |
| `cost.blood` `report.blood` `main.blood` | le coût, les textes et le JSON, les commandes |
