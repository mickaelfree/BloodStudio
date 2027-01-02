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

## Un monde

```sh
build/studio niveau studio/niveau/exemples/LaLanterneVolee.niveau              # essaie et juge, n'écrit rien
build/studio niveau studio/niveau/exemples/LaLanterneVolee.niveau games/Lanterne
build/studio niveau graine 42 3 grotte > mine.niveau                           # un niveau tiré d'un nombre
```

Une ligne `pays` suffit : les niveaux vont alors sur une carte où l'on choisit, trois pays et douze niveaux dans l'exemple. Ennemis qui marchent, volent, chargent ou tirent, plateformes, dalles, ressorts, courants, échelles, clefs, portes, secrets, un gardien par pays, deux pouvoirs à gagner. `studio niveau` seul donne les lettres.

**Une seule règle du jeu.** `lettres/corps.blood` fait bouger le corps, en nombres entiers, soixante fois par seconde. Le studio le compile pour la preuve ; le jeu reçoit le même fichier, pour l'écran et pour le serveur. Après un changement, recopier son texte dans `corps_texte.blood` (un essai le rappelle).

**Le serveur rejoue les touches.** Un écran n'envoie que ses touches. Pièces, drapeau, secret, pouvoir et temps sont trouvés par le serveur, à soixante pas par seconde au plus. Le corps de Roblox attend, tenu, derrière le ciel.

**Le faux joueur** (`lettres/cherche.blood`) cherche les touches qui finissent le niveau, avec ennemis et gardien, en changeant d'idée dix fois par seconde au plus. Il faut :

| | |
| --- | --- |
| finir avec les pouvoirs promis, aucun sans ligne `avec` | sinon refusé, avec la ligne et la colonne du plus loin atteint |
| finir aussi en courant 8 % moins vite et en sautant 4 % moins fort | « trop juste » |
| finir avec les pouvoirs gagnés avant | la partie `play/Monde.play` appuie sur ces touches (`hold`), à l'écran du joueur, qui les envoie au serveur |
| toucher chaque pièce, secret et pouvoir | `plus_tard` et `secret` disent ce qui demande un pouvoir de plus |

**Le juge** (`lettres/juge.blood`) rejoue chaque seconde avec douze mains en avance ou en retard. `courbe` dit combien tombent, `avis` nomme les pics, les endroits morts, ce qui est court ou long.

Réglages du saut, du bord pardonné, de l'appui en avance, de la caméra et des vies : `code/shared/CoteSettings.blood`. Changer `Body` sort de ce qui est prouvé.

**Les graines** : vingt niveaux de difficulté 3 mis côte à côte avaient tous le même sol plat et le même secret, et 44 % de leurs fenêtres de douze carreaux se retrouvaient dans une autre graine. Le sol monte et descend, un morceau sur deux est en miroir quand il le peut, le secret a cinq cachettes : 7 %. Il faut 0,4 s par graine au lieu de 0,2. Ce qui se répète encore : quarante morceaux en tout, et la dernière épreuve est toujours la plus dure de son idée.

## Tes règles

Pour un pouvoir, un objet, un ennemi, un décor ou un effet de plus, ne pas modifier `CoteMonde`, `CoteVue` ou `CoteEcran` : ils ne recevraient plus les corrections.

| Ce qu'on ajoute | Où |
| --- | --- |
| une lettre | `lettre M fantome` dans `jeu.niveau`, avant les pays ; un décor n'a besoin de rien d'autre |
| son dessin | `dessin fantome` dans `pixels/Extra.pixel` : une forme d'attente y est mise |
| un pouvoir, un objet, un ennemi, un effet | `code/shared/CoteExtra.blood`, écrit une fois et gardé : `debut`, `avant`, `apres` pour les règles, `montre` et `effet` pour l'écran. Un exemple de chaque, en lignes `//+` à découvrir |

L'écran et le serveur appellent les mêmes fonctions à chaque pas : nombres entiers, pas de hasard. La preuve du studio ne connaît pas ces règles ; ce sont les parties de `play/`, jouées avec elles, qui disent si un niveau ne se finit plus.

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `main.blood` `monde.blood` `guide.blood` | la commande et son aide |
| `lettres/lire.blood` `carte.blood` | lire le texte ; mettre les niveaux bout à bout |
| `lettres/sauts.blood` | la preuve des niveaux bout à bout |
| `lettres/dessins.blood` | les trois décors, les deux héros, des pixels aux blocs |
| `lettres/cote.blood` | scripts et boutons |
| `lettres/ecrire.blood` `faire.blood` | carte, réglages, parties ; tous les fichiers |
| `lettres/etapes.blood` | d'un obby à des niveaux |
| `lettres/monde.blood` | lire un monde |
| `lettres/corps.blood` `corps_texte.blood` | les règles, et leur texte pour le jeu |
| `lettres/cherche.blood` `juge.blood` `graine.blood` | faux joueur, juge, niveaux tirés d'un nombre |
| `lettres/monde_serveur.blood` `monde_ecran.blood` `monde_carte.blood` | les scripts et les écrans du jeu |
| `lettres/monde_extra.blood` | les lettres et les règles du propriétaire |
| `lettres/monde_dessins.blood` `monde_ecrire.blood` | `pixels/Monde.pixel` ; tous les fichiers du jeu |

`lettres` est un paquet à part, car `studio variant` s'en sert : un programme ne peut pas être dans les `deps` d'un autre.

Essais : `cd studio && blood test niveau` ; `blood test variant` après un changement dans `lettres`.

## Limites

- Rien n'a été joué dans Roblox. À y regarder d'abord : `GuiService.TouchControlsEnabled`, les boutons à deux pouces, la lumière plate, et la correction du plan quand deux joueurs se poussent.
- Le simulateur donne un toucher et sa fin d'un coup : un pouce qui glisse d'une flèche à l'autre n'est pas prouvé.
- `studio robot` atteint tout dans chaque niveau seul. Dans les trois bout à bout (630 studs), sa grille est trop grosse et il dit ne pas atteindre les drapeaux.
- `studio ux` prend les trois boutons du pouce pour une gêne : il ne sait pas que le joystick de Roblox est éteint.
- La miniature et la bande-annonce de `studio make` cadrent mal une carte aussi longue : leur caméra ne connaît pas encore la vue de côté. Les images justes viennent de la fenêtre, `--gestes` et `--image`.
- Dans une variante, un dessin changé dans `pixels/` est gardé, mais la carte n'est pas repeinte.
- Un monde : lire les temps des amis d'un autre serveur passe par `GetFriendsAsync`, que le simulateur n'a pas. Entre amis du même serveur, c'est prouvé.
- Un monde : le faux joueur essaie 60 000 états, deux fois. Quand il s'arrête à cette limite, le refus le dit : ce n'est pas une preuve d'impossible. Une clef hors du chemin est désignée elle-même, pas sa serrure.
- Un monde : un trou d'où l'on ne ressort ni vivant ni mort n'est pas signalé. Le bouton Carte en sort.
- Un monde : un objet de la boutique qui fait courir ou sauter plus n'est pas prouvé, et son temps n'est pas gardé.
- Un monde : `studio robot` et `studio balance` ne connaissent que l'obby de la fiche ; ils disent à tort qu'il n'y a rien à ramasser. `studio ux` compte les douze niveaux de la carte comme douze boutons de trop. `studio note` corrige les deux : elle joue les niveaux.
