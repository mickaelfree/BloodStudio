# Chercher dans le dépôt

```
studio find épée                       au plus huit choix, le meilleur d'abord
studio find modele epee --add JEU      branche ce choix dans le jeu
studio find modele hache, tonneau, tournesol --add JEU      plusieurs d'un coup
studio find épée --images DIR          écrit DIR/index.html, avec une image par choix
studio find --list                     tout ce qui existe, avec la source de chaque objet
studio find épée --libre               seulement ce qui a une licence écrite
studio find --licences JEU             ce que ce jeu a pris ici, et ce qui n'a pas de licence écrite
```

Français ou anglais, accents et petites fautes acceptés. Un mot de genre aide à choisir : `kit`, `écran`, `modèle`, `attaque`, `animation`, `effet`, `musique`, `son`, `matière`, `pixel`, `thème`, `carte`. Un nom de style ou de jeu aussi : `boutique pirate`.

## Réponse

- `choices` : nom, genre, une phrase et `command`, la commande exacte.
- `source` et `license` : le fichier d'origine et la licence qu'il écrit lui-même (`SPDX`), sinon « à vérifier ». Un fichier d'un kit qui n'en dit rien prend celle que `kit.txt` écrit pour tout son dossier.
- `sans_licence` : combien des choix montrés n'ont pas de licence écrite. C'est un constat sur le fichier, pas un avis : demander à l'auteur avant de publier.
- Entre deux objets du même genre qui répondent aussi bien, à un quart de points près, celui qui a une licence passe d'abord. Un objet appelé par son nom entier reste la réponse.
- `read` : un mot corrigé, comme `botique → boutique`. `unknown` : un mot qui ne correspond à rien.
- Rien trouvé : `ok` est faux, `near` donne les mots proches, statut 2.
- `missing` : une partie du dépôt n'a pas pu être lue.

## Brancher

`--add` n'agit que si la demande est claire : le nom entier, sans mot inconnu ni corrigé. Sinon il montre les choix et ne change rien. Il refuse aussi un jeu qui ne se construit pas.

Plusieurs noms entre virgules : le genre du premier vaut pour les suivants. Un seul nom trop vague, et rien ne change. Le jeu n'est vérifié qu'une fois ; s'il refuse, chaque objet est essayé seul, `added` et `refused` disent lesquels. Vingt modèles entiers d'un coup : 12 s la première fois sur un ordinateur, 0,6 s ensuite, dans n'importe quel jeu (23 s un par un, à chaque fois).

| Genre | Ce qui est fait |
| --- | --- |
| kit, attaque, animation, effet | `studio add` du kit qui le contient |
| écran | `studio ui`, dans le style déjà pris par le jeu si aucun n'est donné |
| modèle | le fichier va dans `models/`, avec une grille plus fine si une pièce est trop mince |
| son | kit `sons`, prise 1 dans `sons.txt`, fichiers dans `build/sons` |
| musique, petit son | une recette dans `sounds/` |
| matière | les quatre images de `studio texture` dans `textures/` ; une image changée à la main n'est pas remplacée |
| pixel | une fiche dans `pixels/`, à dessiner avec `studio pixel` |
| thème | `studio theme` : tout le style du jeu |
| carte | `studio world` : une carte avec du relief, et sa fiche `monde.world` |

Un thème et une carte changent tout un jeu : ils ne sont ajoutés que si la demande dit leur genre (`theme pirate`, pas `pirate`).

Recommencer ne change rien. `then` dit ce qui reste à faire. Un modèle n'est pas posé dans la carte, et un son reste muet dans Roblox tant que son fichier n'y est pas envoyé.

## Les licences d'un jeu

`--licences JEU` lit `studio.kits`, `studio.ecrans`, `studio.theme` et les fichiers de `models/`, `pixels/`, `sounds/`, `textures/`. `libre` est vrai quand tout ce qui est reconnu a une licence écrite. `sans_licence` nomme le reste ; `a_toi`, les fichiers qui ne viennent pas d'ici et n'en disent rien. Le code ajouté à la main n'est pas lu, et un objet du catalogue changé depuis est compté dans `a_toi`.

Un jeu neuf fait par une fiche emploie des formes et des sons qui ont leur licence, et des kits dont le fichier n'en dit aucune : la commande les nomme.

## D'où vient la liste

Elle est relue à chaque appel : `kits/`, `styles-jeu/`, les objets de `assets/originaux/`, les modèles de `examples/`, `games/` et `swarm/essais/`, `bloodstudio-audio list`, les formes de `studio game`, les matières de `studio/texture/matieres`, `bloodstudio-pixel recettes`, les thèmes de `studio/theme` et les cartes de `studio/world/exemples`. Aucun nom d'objet n'est écrit dans ce code. `words.blood` ne connaît que la langue : y ajouter un synonyme s'il manque.

## Le bon choix dans les trois premiers

Mesuré sur trente demandes en français simple, dont la bonne réponse était écrite avant la première mesure :

| | avant | après |
| --- | --- | --- |
| `demandes.txt`, regardées pendant le réglage | 14 | 29 |
| `controle.txt`, mesurées une fois la recherche finie | 18 | 27 |

Le second chiffre est le plus juste. Les deux listes ont la même origine : elles ne remplacent pas de vraies demandes de joueurs. `blood test find` refait la mesure. Ne pas changer une demande pour gagner un point ; une nouvelle liste vaut mieux.

Dans une phrase, un mot rare compte plus qu'un mot qui est partout, comme `joueur`. `perdent` et `perdre` sont le même verbe.

## Images

`--images DIR` demande un dossier neuf ou une page déjà faite par cette commande. Un thème et une carte sont vus de haut, dessinés par `studio film`. Un kit sans écran montre sa carte, sinon la première chose qu'il apporte ; `langues`, `mesures` et `vehicule` n'ont rien à dessiner, et la page le dit.

Essai : `blood test find` et `build/studio proof find`.
