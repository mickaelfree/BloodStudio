# Ce qu'on fait plus vite ailleurs, compté en gestes

Le 1er janvier 2027. Un geste : un clic utile, un objet tiré, une touche, une valeur écrite, une ligne de texte ou une commande. Trouver le bon bouton n'est pas compté, ni pour eux ni pour nous.

**Chez nous, tout a été joué**, sur 4 cœurs sans carte graphique ; le temps est celui de la commande. **Chez eux, rien n'a été lancé** : les gestes viennent de leur mode d'emploi, donc aucun temps n'est donné.

- Lus dans leur dépôt : Godot (`godotengine/godot-docs`, `4b5219c8`), Material Maker (`bc8ed144`), Blockbench (son site, `00cb31a1`).
- Unity, Unreal et Blender : leurs sites refusent cette machine. Les gestes viennent d'extraits de leur mode d'emploi officiel donnés par une recherche ; à relire sur la page.

## Où l'on perd du temps en venant chez nous

Dans l'ordre où cela coûte le plus, d'après moi : combien de fois par jour, puis combien de gestes.

| | Ce qu'on veut | Là-bas | Chez nous, joué | Tâche |
| --- | --- | --- | --- | --- |
| 1 | Changer un nombre ou un script **pendant que le jeu tourne** | Godot : une case à cocher une fois, puis enregistrer suffit. Unity : écrire la valeur dans l'inspecteur ; elle se perd à l'arrêt | arrêter, changer, rejouer, revenir à l'endroit ; `studio/desk/README.md:272` : un changement « se voit à l'arrêt » | `regler-en-jouant` |
| 2 | S'arrêter à une ligne et lire les valeurs | Godot : 1 clic dans la marge | impossible : `play … --stop` répond « unknown command ». Il faut écrire des `print` et rejouer | `atelier-debug` |
| 3 | Faire bouger un objet entre deux places (porte, plateforme) | Godot : 8 gestes, sans code (ajouter AnimationPlayer, New, nom, clé, Create, durée, tirer l'objet, clé) | un script de 12 lignes et un bloc ; il marche, essayé en 0,65 s | `decor-vivant` |
| 4 | Cent copies, **une seule différente** | Godot : 2 gestes (choisir, écrire la valeur), et un bouton pour revenir. Unity : pareil | refusé : « expected 0 to 3 quarters ». Il faut copier tout le modèle sous un autre nom | `pieces-vivantes` |
| 5 | Passer de la marche à la course en douceur | Unity : environ 6 gestes (Create State, From New Blend Tree, double-clic, paramètre, deux mouvements) | rien ne le décrit : un script | `graphe-anim` |
| 6 | Retoucher **un** instant d'un geste, ou **une** colline | Blockbench : placer le curseur, tourner l'os, la clé se fait seule. Unreal : un coup de pinceau | changer un nombre parmi les 64 lignes du geste, puis 0,8 s pour revoir des images fixes ; pour la colline, la fiche ou l'image des hauteurs, puis 0,1 s | `editeur-gestes`, `editeur-monde` |
| 7 | Peindre au carreau | Godot : préparer une fois (4 gestes), puis 1 clic par carreau, ou remplir une zone | une ligne par carreau | `tuiles` |
| 8 | Un ennemi qui contourne un mur | Godot : 9 étapes, dont un script d'environ 25 lignes | 2 gestes (`studio add`, un bloc `Ennemi_`), **moins**, mais 22 ennemis sur 192 n'arrivent pas (`ennemis-chemin.task`) | `ennemis-chemin`, `chemins` |
| 9 | Une photo devient une matière | Material Maker : environ 6 gestes (Image, fichier, Make Tileable, deux liens, exporter) | refusé : « calque inconnu « image » » | `matieres-graphe` |
| 10 | Reprendre un modèle changé dans Blender | Godot lit le `.blend` : enregistrer suffit, si Blender est installé | exporter en GLB à chaque fois, puis une commande ; squelette et gestes restent dehors | `fbx-blender` |
| 11 | Un squelette pour un corps à soi | Blender, Rigify : 3 étapes, puis attacher la peau à la main | rien pour un modèle venu d'ailleurs ; `studio perso` seulement pour ses tenues et ses créatures | `fbx-blender` |

Les onze sont déjà dans `swarm/tasks/`. Aucune tâche nouvelle ne sort de ce tableau ; il en donne l'ordre.

## Où c'est chez nous que c'est plus court

| Ce qu'on veut | Là-bas | Chez nous, joué |
| --- | --- | --- |
| Marcher dans un niveau neuf | Unreal : 5 gestes (Games, Third Person, créer, Play, clic dans la vue) ; un personnage dans un décor vide | 3 gestes (`new`, `desk`, J), 0,6 s ; ou une fiche et une commande : un obby entier, dix kits, parties jouées, en 0,6 s |
| Changer un modèle posé cent fois | Godot : 4 gestes (ouvrir, choisir, écrire, enregistrer) | 2 gestes : une ligne du modèle, une commande de 0,11 s ; les 105 arbres changent |
| Une île avec son chemin et ses arbres | Unreal : créer, sculpter, choisir une matière, trois couches, puis cinq réglages avant de peindre les arbres | 6 lignes, 0,11 s : 2 194 blocs, 160 décors, et la preuve qu'on va partout à pied |
| Un premier geste (saluer) | Blockbench : une dizaine de gestes | 2 lignes et une commande, 1,1 s, en R15 et R6 |
| Savoir si tout marche encore | rien de tout fait : il faut jouer, ou écrire ses essais | `studio play` : les parties, sans ouvrir de fenêtre |

L'idée générale : **on commence plus vite chez nous, on retouche plus vite chez eux**. Les tâches qui comptent le plus sont donc celles de la retouche.

## Vu en mesurant

- Un arbre de `studio new` (un tronc et une boule) posé par `.place` devient **50 blocs**, dont 49 pour la boule : 105 arbres font 5 250 blocs, plus que les 5 000 que `studio note` admet pour un téléphone. Ailleurs, une boule posée cent fois est un seul maillage. Dans Roblox, un `MeshPart` demande un numéro : c'est `envoi` qui le donnera ; d'ici là, une boule pourrait être une seule pièce ronde.
- `studio play JEU PARTIE` n'existe pas : la commande est inconnue, et `studio play JEU` rejoue toutes les parties.

## Ce que ces comptes ne disent pas

Un geste à la souris et une ligne à écrire ne coûtent pas le même temps, et une IA paie surtout les lignes. Personne n'a fait la même chose dans les deux, montre en main : c'est l'essai qui manque.
