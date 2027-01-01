# Un jeu de plateforme vu de côté

```sh
bash tools/build-tools.sh niveau
build/studio niveau                                                    # l'aide, et un exemple
build/studio niveau studio/niveau/exemples/PepinsPerdus.niveau games/PepinsPerdus
build/studio niveau games/PepinsPerdus                                 # après avoir changé jeu.niveau ou pixels/
```

Une lettre est un carreau de trois studs. Les niveaux se suivent sur une seule ligne : le drapeau de l'un mène au suivant. Le jeu est un obby du studio : mêmes kits, sauvegardes, boutique et prix, avec une étape par niveau.

Un obby déjà fait se voit aussi de côté : `vue cote` dans une fiche de `studio variant`. Ses étapes deviennent des niveaux ; noms, gains, sauvegardes et parties restent (`lettres/etapes.blood`).

## La preuve

`lettres/sauts.blood` fait voler un corps d'un demi-stud en un demi-stud, dans tous les sens, depuis chaque endroit où l'on tient debout. Il garde un cinquième de marge sur la vitesse et la hauteur de Roblox, comme l'obby : un trou de 6 studs, une marche de 3.

| Refusé, avec sa ligne et sa colonne | |
| --- | --- |
| trou, mur, marche, pièges à la suite, passage bas, plafond qui arrête un saut | du départ à chaque drapeau, puis à l'arrivée |
| pièce que personne ne touche | |
| ennemi sans place pour marcher, ou sous un plafond trop bas | |
| fosse d'où l'on ne ressort ni vivant, ni mort | mettre `^` au fond |

`{"ligne":16,"colonne":22,"message":"… on ne passe pas : un trou de 3 carreaux, et un saut en passe deux."}` Un jeu refusé n'est pas écrit.

Ce que la preuve ne regarde pas : le moment. Un ennemi ou une dalle qui va et vient laisse toujours passer, mais il faut parfois attendre.

## Les dessins

`pixels/Herbe.pixel`, `Grotte.pixel`, `Ville.pixel` et `Heros.pixel` sont des fichiers de `studio pixel`, tout en lettres. Redessiner, puis relancer `studio niveau JEU` : la carte et les écrans suivent, et le fichier changé reste. Une recette se change d'abord en lettres avec `--fige`.

Les pixels sont posés en blocs dans la carte et sur l'écran de chaque joueur : rien à envoyer sur Roblox. Au-delà de 1 800 blocs, seule la surface est peinte.

## La pièce `cote` (`lettres/cote.blood`)

- **Serveur** : il remet sur le plan z = 0 qui en sort, décide qui rencontre un ennemi, qui lui saute dessus, et qui prend une porte. La place d'un ennemi se calcule avec l'horloge commune : rien n'est envoyé.
- **Caméra** : elle suit par un ressort sans rebond, regarde un peu devant, et ne monte pas pendant un saut.
- **Mains** : flèches, A ou Q et D, manette ; sur un écran tactile, gauche, droite et saut, à la place du joystick de Roblox.
- **Fonds** : ciel, loin, milieu, à trois distances. Quelques copies changent de place quand l'œil avance ; leur nombre ne dépend pas de la longueur du niveau.

Réglages : `code/shared/CoteSettings.blood`.

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `main.blood` `guide.blood` | la commande et son aide |
| `lettres/lire.blood` `carte.blood` | lire le texte ; mettre les niveaux bout à bout |
| `lettres/sauts.blood` | la preuve |
| `lettres/dessins.blood` | les trois décors, les deux héros, des pixels aux blocs |
| `lettres/cote.blood` | scripts et boutons |
| `lettres/ecrire.blood` `faire.blood` | carte, réglages, parties ; tous les fichiers |
| `lettres/etapes.blood` | d'un obby à des niveaux |

`lettres` est un paquet à part, car `studio variant` s'en sert : un programme ne peut pas être dans les `deps` d'un autre.

Essais : `cd studio && blood test variant niveau` (prend aussi `lettres`).

## Limites

- Rien n'a été joué dans Roblox. À y regarder d'abord : `GuiService.TouchControlsEnabled`, les boutons à deux pouces, la lumière plate, et la correction du plan quand deux joueurs se poussent.
- Le simulateur donne un toucher et sa fin d'un coup : un pouce qui glisse d'une flèche à l'autre n'est pas prouvé.
- `studio robot` atteint tout dans chaque niveau seul. Dans les trois bout à bout (630 studs), sa grille est trop grosse et il dit ne pas atteindre les drapeaux.
- `studio ux` prend les trois boutons du pouce pour une gêne : il ne sait pas que le joystick de Roblox est éteint.
- La fenêtre et `studio replay` dessinent leur figure par-dessus le héros, même quand un script l'a rendue transparente.
- La miniature et la bande-annonce de `studio make` cadrent mal une carte aussi longue : leur caméra ne connaît pas encore la vue de côté. Les images justes viennent de la fenêtre, `--gestes` et `--image`.
- Dans une variante, un dessin changé dans `pixels/` est gardé, mais la carte n'est pas repeinte.
