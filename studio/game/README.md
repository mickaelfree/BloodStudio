# La fiche

Un texte d'environ 40 lignes décrit un jeu entier. Le studio le lit, signale toutes les erreurs d'un coup, puis fabrique la carte, les modèles et les réglages.

```
nom MineRush
genre simulateur
theme mine
langue francais
monnaie Or depart 50
monnaie Gemmes
zone Carrière
  objet Rocher gain 5 coups 3 nombre 10
  objet Cuivre gain 12 coups 5 nombre 6 couleur orange
zone Grotte prix 500
  objet Rubis gain 1 Gemmes coups 10 nombre 3 modele cristal couleur rouge
zone Volcan prix 20 Gemmes
  objet Diamant gain 200 coups 12 nombre 5
article Pioche en fer prix 150 force 2
oeuf Œuf de pierre prix 100
  pet Taupe chance 60 bonus 10
  pet Dragon chance 10 bonus 100
cadeau 25 50 100
```

## Écrire une ligne

Un mot, un nom, puis des réglages dans l'ordre voulu. Les espaces du début, les accents et les majuscules des mots ne comptent pas. Une ligne qui commence par `#` est ignorée.

| Mot | Combien | Réglages |
| --- | --- | --- |
| `nom` | 1, obligatoire | le nom du jeu |
| `genre` | 0 ou 1 | `simulateur`, le seul pour le moment |
| `theme` | 0 ou 1 | `mine` (sans cette ligne), `foret`, `bonbon`, `espace` |
| `langue` | 0 ou 1 | `anglais` (sans cette ligne) ou `francais` : les textes des écrans |
| `monnaie` | 1 à 3 | `depart` : 0 à 1000000000, sinon 0. Un seul mot |
| `zone` | 1 à 8 | `prix`, sauf pour la première, qui est gratuite |
| `objet` | 1 à 6 par zone | `gain` obligatoire ; `coups` 1 à 1000, sinon 3 ; `nombre` 1 à 20 ; `retour` 1 à 3600 secondes, sinon 8 ; `modele` ; `couleur` |
| `article` | 0 à 20 | `prix`, et au moins un effet : `force` 2 à 100, `vitesse` 17 à 100, `saut` 51 à 200 |
| `oeuf` | 0 à 6 | `prix` |
| `pet` | 1 à 8 par œuf | `chance` 1 à 1000000, `bonus` 0 à 1000 %, `couleur` au choix |
| `cadeau` | 0 ou 1 | 1 à 14 nombres, un par jour |

- Un `objet` va dans la `zone` au-dessus, un `pet` dans l'`oeuf` au-dessus.
- `prix`, `gain` et `cadeau` : un nombre entier de 1 à 1000000000. Le nom d'une monnaie peut suivre le prix ou le gain. Sans nom, c'est la première monnaie.
- 40 objets debout par zone et 200 par jeu au plus. Sans `nombre`, un objet en a 8, ou moins s'il manque de place.
- `chance` compare les animaux d'un œuf : 60 sort six fois plus souvent que 10.
- Un animal peut être dans deux œufs, avec le même bonus et la même couleur.
- Un prix doit être dans une monnaie que les joueurs peuvent gagner. Pour une zone, il faut la gagner dans une zone d'avant.

## Noms

- 1 à 24 caractères, sans `"`, `$`, `<`, `>`, `\`, `` ` ``, `{` ni `}`.
- Le nom court sert dans le jeu : sans accents ni signes, une majuscule à chaque mot. `Pioche en fer` donne `PiocheEnFer`. Il commence par une lettre.
- Deux lignes du même mot n'ont jamais le même nom court, même si seules les majuscules changent. Deux objets ne peuvent pas changer seulement par un nombre à la fin : le jeu numérote déjà les siens, `Rocher1`, `Rocher2`…
- Noms réservés. Zones : Carte, Terrain, Camera, Depart, Recolte, Zones. Objets : Terrain, Depart, Camera, Head, Torso, Handle.
- Un nom peut contenir le mot d'un réglage : `article Potion de force prix 150 force 2`.

## Modèles et couleurs

Modèles : `rocher`, `cristal`, `arbre`, `champignon`, `buisson`, `sucette`, `gateau`, `caisse`, `tonneau`, `meteorite`.

Couleurs : `blanc`, `noir`, `gris`, `rouge`, `orange`, `jaune`, `vert`, `bleu`, `violet`, `rose`, `marron`, `beige`, `turquoise`, `cyan`, `dore`, `argent`, avec `clair` ou `fonce` si besoin, ou un code comme `#FF8800`.

Sans ces réglages, le studio choisit d'après le nom (Rubis est un cristal rouge) ou d'après le thème, et deux objets ne se ressemblent jamais.

## Erreurs

`read` donne 20 erreurs au plus, dans l'ordre des lignes. Chacune a le numéro de la ligne, ce qui était attendu, une phrase et une ligne juste.

- Recopier l'exemple à la place de la ligne. S'il manque une ligne (ligne 0, zone sans objet, œuf vide, objet sans zone), l'exemple est la ligne à ajouter.
- Un exemple qui commence par `#` veut dire : cette ligne est en trop.

## La carte

`world` donne `maps/Carte.scene`, un fichier `maps/ZONE.place` par zone et les modèles.

- Les zones se suivent vers -Z, séparées par une barrière `Wall_ZONE` de 14 studs de haut sur toute la largeur. `Sol_ZONE` est le sol, `Arrive_ZONE` le point d'arrivée, `Depart` le début du jeu.
- Un chemin libre de 10 studs passe au milieu. Chaque objet a 4 studs libres autour de lui.
- 1800 blocs au plus : une fiche très remplie a des modèles plus simples et moins de décor.
- Même fiche, mêmes fichiers. Les places viennent du thème et des noms des zones, jamais du hasard.

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `game.blood` | ce que contient une fiche lue |
| `spell.blood` | accents, noms courts, nombres, couleurs, mots proches |
| `read.blood` | lecture et erreurs |
| `guide.blood` | l'aide affichée par `studio game` |
| `shapes.blood` | les modèles, boîte par boîte |
| `themes.blood` | les couleurs et le décor des thèmes |
| `world.blood` | la carte |
