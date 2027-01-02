# Dire une règle au lieu d'écrire un script

`regles/NOM.regles`, dans le dossier du jeu : une ligne, une règle.

```
# la mine
quand un joueur touche Lave : dégâts 20
toutes les 30 s : poser Coffre à Plage
quand Or atteint 100 : ouvrir Porte, message "Bravo"
quand un joueur touche Cloche, une fois par joueur : donner 50 Or
quand un joueur touche Porte : payer 50 Or, ouvrir Porte pendant 10 s, sinon : message "Il faut 50 Or"
```

```sh
build/studio regles games/NOM            # dit ce que chaque règle fera, écrit le script et les parties
build/studio regles games/NOM --voir     # sans rien écrire
build/studio regles games/NOM --noms     # les noms du jeu, et les fonctions de ses kits
build/studio play games/NOM              # joue une partie par règle
```

`--json` pour un programme. Sortie 2 : une ligne est à corriger, et rien n'est écrit. En anglais, les mêmes mots (`when a player touches Lave: damage 20`) donnent les mêmes octets. Les mots communs avec les dialogues et les comportements : [VOCABULAIRE.md](VOCABULAIRE.md).

## Quand

| | |
| --- | --- |
| `un joueur touche X`, `clique sur X`, `appuie sur E près de X` | par joueur et par objet, une fois par seconde au plus |
| `un joueur entre dans ZONE`, `quitte ZONE` | un bloc, une carte entière, ou une zone du kit `zones` ; regardé quatre fois par seconde |
| `un joueur arrive`, `quitte le jeu`, `meurt`, `réapparaît` | |
| `Or atteint 100`, `Or descend sous 10` | au passage, pas pour qui arrive avec |
| `la vie descend sous 30`, `la vie atteint 100` | |
| `3 joueurs sont dans ZONE` | |
| `la partie commence`, `toutes les 30 s`, `après 2 min` | aucun joueur : `pour chaque joueur : …` ensuite |
| `Zones.on_open`, `Recolte.on_break`… | ce qu'annonce un kit du jeu, avec son joueur |

Avant `:`, au choix : `, une fois par joueur`, `, une seule fois`, `, si Or >= 50`.

## Faire

`donner` `enlever` `payer` une monnaie · `dégâts` `soigner` `tuer` · `message` `jouer` `ouvrir l'écran` · `ouvrir` `fermer` `cacher` `montrer` `enlever` `poser` `faire tomber` un objet · `monter X de 20 en 3 s` `déplacer X à Y en 3 s` · `téléporter à` `départ à` · `vitesse` `saut` · `attendre` · `si … : …, sinon : …` · `pour chaque joueur dans ZONE : …` · une fonction d'un kit : `Quetes.progress Pommes 1`, sans dire le joueur.

- Après `vitesse`, `saut` et `ouvrir` : `pendant 10 s`. Après une action sur un joueur : `à tous`.
- `poser X à Y` n'en met pas un second tant que le premier est là. Au hasard : 20 du même nom au plus.
- Dans une règle qui part de X, X est celui qui a été touché ; ailleurs, tous ceux de ce nom.
- `monter`, `déplacer`, `attendre` : la suite vient après. Une règle qui déplace ne repart pas avant sa fin.
- Plusieurs règles avec le même départ : dans l'ordre du fichier.

## Ce que l'outil écrit

| Fichier | |
| --- | --- |
| `code/server/Regles_NOM.blood` | les règles, chacune sous sa phrase : lisible, à reprendre à la main si l'on veut |
| `code/server/Regles.blood`, `code/client/ReglesScreen.blood` | les mêmes dans tous les jeux |
| `ui/Regles.ui` | l'écran des messages, écrit une fois : il est au jeu |
| `play/Regle_NOM_3.play` | la partie de la troisième règle |

Refaire ne touche à rien d'autre. Un fichier changé à la main est gardé et l'outil le dit ; l'effacer pour qu'il soit refait. Une règle retirée emporte sa partie. Tout est décidé par le serveur ; un joueur parti au milieu n'est pas une erreur, et la règle finit ce qui ne le regarde pas.

## Ce qu'il voit

| | |
| --- | --- |
| `boucle` | des règles qui se relancent sans fin : **refusées** |
| `contraire` | deux règles au même départ qui se défont, quand leurs conditions peuvent être vraies ensemble |
| `jamais` | un objet qui n'est sur aucune carte, une monnaie que rien ne donne, une condition impossible |
| `prix` | `enlever 25 Or, vitesse 32` : qui n'a rien a la vitesse quand même ; écrire `payer` |
| `vide` | une action sur un mort ou sur un joueur parti ; sa monnaie aussi : sa partie est déjà gardée |
| `muet` | un son sans numéro Roblox |

## Mesures

Jeu d'essai : `essai/Ile.scene` avec les kits `monnaie` et `boutique`. Épreuves : `game_tests.blood`.

| | |
| --- | --- |
| Trente règles écrites avant la première ligne de code (`essai/trente.regles`) | 30 lues au premier passage ; 28 font ce qu'elles disent, 1 est signalée `prix`, 1 ne peut pas arriver et l'outil dit pourquoi |
| Leurs parties | 29 sur 29 passent, et chacune échoue quand on vide sa règle |
| Trente phrases libres, écrites l'outil fait (`essai/libres.regles`) | 13 lues, puis 24 une fois les tournures ajoutées ; les 6 autres disent quoi écrire |
| Dix règles contre le même jeu en script (`essai/Dix.blood`, mêmes parties) | 10 lignes contre 138, 634 octets contre 4571 |
| Cent règles, un joueur | quatre images par seconde coûtent 378 instructions (médiane), les autres presque rien ; 3 743 pour la pire, à l'arrivée |
| Lire trente règles, écrire 34 fichiers | 13 ms |

## Ce qui n'est pas prouvé

- Rien n'a été essayé dans Roblox.
- Les deux fois trente règles viennent de l'agent qui a fait l'outil : avant le code pour les premières, mais pas d'une autre personne.
- Les tokens n'ont pas été comptés, faute d'outil : ce sont des octets.
- La partie d'une règle compte ce que font les règles, pas les autres scripts. Elle peut échouer si un script donne aussi quelque chose au même moment : c'est alors à regarder.
- Ne se lisent pas dans une partie : un son, une fonction de kit. Une règle qui ne fait que cela n'a pas de partie.
- `studio lang` relève les messages des règles, mais aussi, à tort, les noms des sons et des écrans. Une partie dans une autre langue n'a pas été essayée.

Pas encore : un jeu reçu de Roblox (`src/`), un nombre au hasard, `tous les joueurs sont dans`, une règle sur plusieurs lignes.
