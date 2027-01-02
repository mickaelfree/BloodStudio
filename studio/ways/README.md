# Trois façons de faire le même jeu

```sh
build/studio ways FICHE DOSSIER                          # trois directions, côte à côte : DOSSIER/index.html
build/studio ways FICHE DOSSIER combat:espace obby:bonbon tycoon:foret   # les choisir
build/studio ways diff JEU JEU                           # en quoi deux jeux diffèrent ; statut 2 s'ils sont presque pareils
build/studio ways take JEU                               # les pièces qu'on peut y prendre
build/studio ways take JEU PIÈCE AUTRE_JEU               # en prendre une ; --essai n'écrit rien
```

## Trois directions

- La première garde le genre et le thème de la fiche, avec ses premières lignes. Les deux autres reprennent ses noms, sa monnaie et ses articles dans un autre genre et un autre style.
- Chaque dossier est un jeu entier : parties jouées, robot, note, place Roblox. `images/` montre la carte et trois moments, dessinés par `studio film`.
- Une dizaine de secondes. Même fiche, mêmes octets. `DOSSIER` doit être neuf ; un refus n'y laisse rien.
- Styles : tous ceux de `studio theme`, pour les cinq genres et `naval` (`naval:pirate` après le dossier, ou une fiche navale). Aucune autre fiche ne devient navale sans le demander.
- `studio game` et `studio theme` se relancent sur un de ces jeux comme sur tout autre : le style est dans `studio.theme`.

## La mesure

De 0 (pareil) à 100 % (rien en commun) :

| | Ce qui est comparé |
| --- | --- |
| dessin | quatre images du jeu : leurs couleurs (OKLab), et où elles sont |
| boucle | les gestes de la partie `Histoire`, et les scripts du serveur qui y répondent |
| carte | le sol vu de haut, sans ses couleurs ; donné pour information |

Deux directions doivent différer d'au moins 38 % en dessin **et** 35 % en boucle. `diff` refuse quand les deux sont en dessous. Les seuils sont placés entre ces paires :

| Paire | dessin | boucle |
| --- | --- | --- |
| le même jeu | 0 | 0 |
| autres prix et quantités | 17 | 0 |
| autres noms | 31 | 0 |
| obby plus long | 20 | 0 |
| autre style, même genre | 45 à 92 | 0 |
| autre genre et autre style | 45 à 92 | 57 à 100 |

Ce sont des choix, pas des vérités : aucun joueur n'a été interrogé.

## Une seule pièce

| Pièce | Ce qui vient |
| --- | --- |
| `carte` | la carte et ses modèles, en décor : aucun script ne s'en sert |
| `ambiance` | lumière, matières, particules, éclats ; `--remplace` change celle du jeu |
| un kit du jeu (`obby`, `tycoon`, `course`, `ennemis`, `vagues`, `recolte`, `pets`…) | ses fichiers **avec les réglages du jeu de départ**, les kits dont il a besoin s'ils manquent, et le sol où il se joue |

- Le sol est posé à côté de celui du jeu. Une dalle près de l'arrivée y mène, une autre en revient. Dans un obby, chaque étape a la sienne.
- Une monnaie absente devient la première du jeu (c'est dit dans `notes`) ; les armes deviennent celles du jeu ; les bandeaux de l'écran descendent sous ceux qui sont là.
- Tout est essayé sur une copie : les parties du jeu, celles de la pièce avec l'argent de départ de la source, puis le robot. Un nouveau défaut grave, une partie perdue ou un texte caché : rien n'est écrit.
- Un score que le jeu fait lui-même n'est pas gardé par la sauvegarde qui arrive avec une pièce : `notes` donne la ligne à écrire pour le garder.
- `zones`, `tutoriel`, `menu`, `sons`, `mesures` et `langues` parlent du jeu entier : ils ne se prennent pas seuls.

## Limites

- Essayé dans le simulateur, pas dans Roblox.
- Le personnage d'un film marche sans éviter les pièges : dans un obby, deux images montrent l'étape plutôt que le joueur.
- Une arène ou un terrain arrivent avec toute leur carte, pas un morceau.
- Les prix d'une pièce ne sont pas réglés pour le jeu qui la reçoit : `studio balance` ensuite.
- Un joueur qui a passé une étape d'obby réapparaît sur elle ; la dalle de l'étape le ramène.

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `brief.blood` | d'une fiche à trois petites fiches |
| `proto.blood` | le petit jeu, son style, ses images, sa note |
| `measure.blood`, `colour.blood` | en quoi deux jeux diffèrent |
| `page.blood` | la page et le JSON |
| `piece.blood`, `ground.blood` | une pièce et ce qui la suit ; les blocs d'une carte |
| `take.blood` | l'essai sur une copie, puis l'écriture |
| `disk.blood`, `main.blood` | fichiers, programmes, commande |

Essais : `cd studio && blood test ways`, 45 secondes, avec les programmes de `build/`.
