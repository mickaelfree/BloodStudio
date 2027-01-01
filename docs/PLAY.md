# Jouer dans la fenêtre : le contrat

Aujourd'hui, `live.blood` rejoue la partie depuis le début toutes les 0,5 s. C'est trop lent pour un vrai jeu (Pet Blitz : 1,7 s de chargement, 17 000 objets). Le jeu doit être chargé **une fois** dans un processus qui reste ouvert.

## Le processus

`bloodstudio-luau --live [--game]`, avec les limites de `--game` pour la mémoire, et un temps de calcul limité **par pas**. L'éditeur l'arrête quand la partie s'arrête ou que la fenêtre se ferme. Il ne bloque jamais la fenêtre.

Entrée : `program N\n` puis N octets de Luau, ensuite des ordres, un par ligne, champs séparés par une tabulation, texte échappé avec `\t \n \\` :

| Ordre | Effet |
| --- | --- |
| `screen LARGEUR HAUTEUR` | Taille de la vue 3D, en pixels. |
| `join NOM X Y Z` | Un joueur arrive. |
| `at NOM X Y Z` | Où la fenêtre a déplacé son personnage. |
| `touch NOM ID` / `leave NOM ID` | Contact avec un bloc. |
| `click NOM ID` | Clic sur un élément d'interface. |
| `wheel NOM ID CRANS` | Molette sur une liste. |
| `canvas ID L H` | Cet écran du décor est vu à cette taille ; `0 0` : on ne le voit plus. |
| `key NOM TOUCHE down/up` | Clavier. |
| `step SECONDES` | Avance le temps, puis répond. |

Réponse à chaque `step`, seulement ce qui a changé, terminée par une ligne `.` :

| Ligne | Sens |
| --- | --- |
| `part ID X Y Z LX LY LZ R G B YAW TRANSPARENCE SOLIDE TANGAGE ROULIS` | Bloc nouveau ou modifié. |
| `part … VX VY VZ RX RY RZ` | Six champs de plus pour un bloc ancré qui a une vitesse, puis une rotation en radians par seconde. |
| `copy DE ID` | Avant le premier `part` d'un bloc cloné par un script : même forme et mêmes images que DE. |
| `gone ID` | Bloc ou élément d'interface disparu ou caché. |
| `at NOM X Y Z` | Un script a déplacé le personnage. |
| `walk NOM VITESSE SAUT LIBRE` | Comment la fenêtre peut déplacer ce personnage. LIBRE vaut 0 s'il est mort ou ancré. |
| `gui ID ORDRE X Y L H GENRE FOND_R FOND_G FOND_B FOND_T TEXTE_R TEXTE_G TEXTE_B TEXTE_T TAILLE ARRONDI CLIC TEXTE` | Élément visible du premier joueur, en pixels, déjà découpé et trié ; GENRE vaut `frame text button image field` ; CLIC vaut 0 ou 1. |
| `board` `unboard` `limb` `bsize` `bgui` `bgone` | Écrans du décor, décrits en tête de `studio/sim/existing_gui.blood`. |
| `log NIVEAU TEXTE` | `info warn error`, avec le script et sa ligne. |
| `fail RAISON` | La partie s'arrête. |

ID est un entier stable pendant la partie. Ceux de l'interface commencent à 1000000000. La ligne `gui` peut avoir d'autres champs après TEXTE. Pour une image, TEXTE est vide : son numéro et sa découpe sont dans ces champs, décrits en tête de `studio/sim/existing_gui.blood`. Le fichier est lu par la fenêtre dans `$BLOODSTUDIO_ASSETS/ID`, sinon `~/.cache/blood-studio/assets/ID`. Pas de hasard ni d'horloge réelle : les mêmes ordres donnent les mêmes réponses. `studio play` ne change pas et reste la preuve automatique.

## Partage

- **play-moteur** : le processus, les ordres, `part gone at log fail`, la boucle de l'éditeur, le lancement sur un jeu neuf **et** un jeu existant (`base/`).
- **play-interface** : les lignes `gui` (calcul des positions dans le simulateur, fonction `__gui()` d'un nouveau fichier `studio/sim/existing_gui.blood`), leur dessin par-dessus la vue 3D et les clics.
- **editeur-blood** : écrire et convertir les scripts en Blood depuis la fenêtre.
