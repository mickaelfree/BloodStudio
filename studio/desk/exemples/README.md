# Gestes et départs de la fenêtre

## Les parcours

Chaque fichier `.gestes` se suit sans écran (`--gestes`) ou dans une vraie fenêtre (`--main`). `first_tests.blood` les joue des deux façons et compare les jeux et les images.

| Fichier | Ce qu'il fait |
| --- | --- |
| `premier-jeu.gestes` | dans un dossier vide, sans nom de jeu : un genre, un nom, et l'on joue |
| `changer-un-prix.gestes` | la fiche en questions : le prix de la deuxième zone |
| `essayer-un-style.gestes` | un style sur une copie, joué, puis gardé |
| `poser-un-modele.gestes` | la bibliothèque en images : un coffre, posé |
| `quoi-faire.gestes` | ce qui manque au jeu, et le bouton Corriger |
| `village.gestes` | un petit village sur un jeu neuf |
| `pixel-dessin.gestes` | un premier dessin en pixels, sur un jeu neuf : corps, oreilles en symétrie, ombre, contour, yeux (`pixels_tests.blood`) |

```sh
mkdir -p essai/games && cd essai
bloodstudio-desk --gestes …/premier-jeu.gestes --image jeu.png
bloodstudio-desk games/MaRuche --gestes …/changer-un-prix.gestes --image prix.png
```

## Les départs

`depart/` contient les genres de l'accueil, dans l'ordre de leur nom. Un genre de plus est un texte et une image, sans code :

- le texte se termine par `.fiche` (`studio game`), `.niveau` (`studio niveau`) ou `.world` (`studio new`, puis `studio world` sur une carte vide) ;
- `# titre` et `# dit` sont les mots de sa carte ;
- `# demande MOT question` pose une question : la réponse devient le nom de la première ligne qui commence par MOT. La première question est toujours le nom du jeu ;
- l'image a le même nom, en `.png`, de 480 sur 300 : `bloodstudio-render_cli JEU.rbxl --camera X,Y,Z,ANGLE,PENTE --size 480x300 -o …`.

Les prix d'un départ sont ceux de `studio balance --write`. `first_depart_tests.blood` fait chaque jeu et refuse une note sous 90 ou une étape « à faire » dans `studio pret` (sauf les fichiers à envoyer et la publication, qui sont à l'auteur).

Un texte dont `studio game` ne connaît pas encore le genre reste caché. Un genre connu sans texte ici se montre quand même, avec le plus court jeu que donnent les exemples de la commande.
