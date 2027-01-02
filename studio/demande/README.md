# Est-ce bien le jeu demandé ?

```sh
build/studio demande idee.txt                       # l'idée, en promesses
build/studio demande idee.txt JEU.fiche             # ce que la fiche fait, et la ligne à écrire pour le reste
build/studio demande games/NOM --idee idee.txt --garder   # le jeu : chaque promesse, sa partie, sa seconde
build/studio demande games/NOM --images DOSSIER     # et l'image de chaque instant
build/studio demande games/NOM --plan DOSSIER       # contre l'idée de départ, celle du plan
```

Une idée devient une courte liste de promesses : ce qu'on fait, à quoi, et où. Un nom n'est pas un geste : `ennemi Habitant` est un habitant que l'on frappe, pas un habitant que l'on sauve.

L'idée d'un jeu est dans `idee.txt`, ou dans les lignes `# Idée : …` de sa fiche, que `studio plan` écrit.

| `etat` | |
| --- | --- |
| `faite` | une partie le montre ; `preuve` dit laquelle, la seconde, l'action, ce qui a changé |
| `écrite` | la fiche le dit ; sans jeu, rien n'est joué |
| `jamais jouée` | la fiche le dit, aucune partie ne le montre |
| `nom seul` | le nom est dans la fiche, avec un autre geste ; `pourquoi` donne la ligne |
| `absente` | rien ne le fait ; `ecrire` donne la ligne ou le kit, quand il y en a |
| `pas mesuré` | « rigolo », « sans tomber », « le plus vite possible » : à regarder soi-même |

`part` : un geste compte trois fois plus qu'un lieu. `suite` : la première chose à faire, `null` quand tout est tenu. Sortie 0 tout est tenu, 2 sinon.

- `vu` : ce qu'on voit de la chose à cet instant, par l'œil du joueur quand le jeu mène sa caméra (première personne, caméra posée), sinon de derrière lui : `bien visible`, `hors du cadre`, `cachée par « … »`, `trop petite`, `de la couleur du fond`. Calculé sur les blocs, sans image. Absent quand la chose est dessinée autrement (un ennemi, un écran) : rien n'est deviné.
- `forme` : la chose prend une forme du décor alors que le catalogue a un modèle à son nom.
- `temoin` : la fiche fait foi. Une promesse de `play/promesses.txt` ou une partie écrite par `studio game`, changée ou effacée à la main, est dite, et jouée telle que la fiche l'écrit dans une copie. `rate` donne ce que le jeu ne tient plus.

## Comment un geste est prouvé

Les parties de `play/` sont coupées après les premières actions sur la chose, jouées par `studio/replay`, quatre à la fois ; puis entières pour ce qui n'a pas été vu. Le serveur doit dire le résultat juste après une action sur cette chose :

| Ligne | Ce qui doit changer |
| --- | --- |
| `objet`, `ennemi`, `etape`… | le score du joueur monte |
| `article`, `oeuf`, `machine`… | il baisse, ou la machine apparaît |
| `action`, `porter` | `Fait_VERBE` ou `Fait_CHOSE`, l'attribut que le kit `actions` augmente |
| `propage`, `change` | une nouvelle chose apparaît ; sinon, un joueur attend sans rien faire |
| `circuit`, `arene`, kits `clients`, `manches` | leur compte : `Best_`, `BestWave`, `ClientsServed`, `Round` |

## Mesures

- `essai/fiches.txt` : pour les vingt idées de `studio/plan/essai/vingt.txt`, une bonne fiche et une trompeuse qui porte les mots, écrites avant de lancer le juge. La bonne est devant vingt fois sur vingt dès le premier essai. Le même auteur a écrit le juge et les fiches : ce n'est pas une mesure indépendante.
- Le jeu de pompiers où l’on frappe les habitants : 7 sur 100 ; celui dont la fiche éteint, propage et ramène : 100. `plan mots` leur donnait 44 et 22.
- De 2 à 8 secondes par jeu, quatre cœurs.

## Limites

- Le français seulement. L'ordre des mots est suivi, pas le sens : une phrase tordue donne une promesse fausse. Lire `studio demande idee.txt` d'abord.
- Une preuve dit que le geste se fait, pas qu'il est amusant.
- Un script écrit à la main qui pose `Fait_…` sans rien faire trompe le juge.
- Un œuf ouvert prouve l'animal promis, même si le sort en donne un autre.
- Rien n'a été essayé dans Roblox.

| Fichier | Rôle |
| --- | --- |
| `words.blood` | les gestes, et les lignes ou les kits qui les font |
| `tokens.blood`, `idea.blood` | la phrase lue, ses promesses, ce qui s'adresse au studio |
| `judge.blood` | la fiche contre les promesses |
| `cli/shown.blood`, `cli/view.blood` | l'instant dans une partie, et ce qu'on y voit |
| `cli/witness.blood` | la fiche comme témoin |
