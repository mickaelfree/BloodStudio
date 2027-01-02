# Un jeu fait à plusieurs, en morceaux

Cinq agents font chacun sa part dans un dossier à lui. Une commande en fait un jeu, le joue, et dit qui casse quoi.

```sh
build/studio assemble                                        # montre un plan
build/studio assemble games/MonJeu --decoupe 4               # les zones de quatre agents, et qui appelle qui
build/studio assemble games/MonJeu --decoupe 4 --write travail   # un dossier par agent, son contrat, et travail/plan.txt
build/studio assemble travail games/Reuni                    # le jeu, joué, et chaque morceau joué seul
build/studio assemble travail games/Reuni --vite             # sans jouer chaque morceau seul
```

Le plan :

```
nom Reuni
kit monnaie boutique
reglage monnaie.Start 100
sans play/Boutique.play
piece carte
piece mer
  avant carte
  renomme Porte PorteMer
```

Un morceau est un dossier fait comme un jeu, à côté du plan ou dessous. Il peut partir de `studio new` et avoir ses kits : les exemples restés comme au premier jour et les fichiers des kits qu'il n'a pas changés ne comptent pas comme les siens.

## Quand deux morceaux se contredisent

Rien n'est écrit. La réponse (`heurts`) donne les deux auteurs et la ligne du plan qui règle la question.

| Les deux écrivent | Ce qui se passe |
| --- | --- |
| le même fichier, pareil | rien à dire |
| le même fichier d'un kit, à des endroits différents | les deux changements sont réunis (`reunis`) |
| deux réglages différents du même fichier | réunis |
| le même réglage, deux valeurs | heurt : `reglage monnaie.Start 50` |
| le même fichier, autrement | heurt : `avant AUTRE`, `sans FICHIER` ou `renomme` sous la ligne `piece` |
| deux fichiers qui deviennent le même objet de Roblox | heurt |
| un mot qu'un seul script peut prendre (`ProcessReceipt`) | heurt |
| le même nom d'objet, ou le même message | le jeu est écrit, et c'est dit (`doubles`) : `renomme`, ou `accepte NOM` si c'est voulu |
| `JOURNAL.md` | les deux, l'un après l'autre |

## Relancer

- Seuls les fichiers qui changent sont écrits. Une partie déjà jouée avec les mêmes morceaux n'est pas rejouée.
- Ce que vous avez changé à la main dans le jeu reste, comme avec `studio game` : les objets un par un (`studio retouches`), le reste ligne par ligne. Quand un morceau a changé les mêmes lignes, la vôtre reste et c'est dit.
- Même plan, mêmes octets. `studio.assemble` dit quel morceau a écrit chaque fichier.
- `studio game` et `studio theme` refusent un jeu assemblé : changer le morceau, puis relancer.

## Chaque morceau seul

Chaque morceau est joué avec les kits du plan, et un sol s'il n'a pas de carte. Si ses parties échouent, le studio cherche de quels autres morceaux il a besoin : `avec carte`. Le petit jeu reste dans `build/assemble/seul/MORCEAU`, ouvrable par `studio desk`.

Une partie qui échoue dans le jeu entier est rejouée en ajoutant les morceaux un à un : le premier qui la fait échouer est nommé.

## Limites

- Le premier passage joue chaque partie plusieurs fois : compter trois à quatre fois le temps de `studio play`. `--vite` pour aller vite.
- La découpe suit les liens que `studio context --zones` voit. Un nom calculé lui échappe. Les noms d'objets et d'écrans sont cherchés comme mots : un mot courant peut y être pris pour un lien.
- Un nom d'objet n'est dit double que s'il est posé une fois par chacun : dix rochers de chaque côté sont un décor.
- Un seul coupable est nommé. Quand il faut deux morceaux ensemble pour casser une partie, c'est le dernier ajouté.
- Ce qui n'est pas du texte (image, son, .glb) ne se réunit jamais : un morceau ou l'autre.
