# bloodstudio-view

Le vrai rendu de la fenêtre : formes, textures, lumière, ciel et particules de
`studio/render`, dans un programme à part. La fenêtre ne lie pas OpenGL, ne
bloque pas pendant la lecture des fichiers et ne tombe pas avec un pilote
graphique. Sans ce programme, ou s'il échoue, elle dessine des boîtes.

`studio/native/full_view.h` le lance et parle avec lui. Un mot `play` après son
nom : la place est jouée. Les modèles rangés dans ReplicatedStorage, ServerStorage,
StarterPack… sont alors lus aussi, et cachés jusqu'à ce qu'un script les copie.

| Entrée | Contenu |
| --- | --- |
| fichier 3 | mémoire partagée : deux images de même taille, 4 octets par point (bleu, vert, rouge, rien) |
| fichier 4 | la place, en `.rbxl` |
| `BLOODSTUDIO_ASSETS` | dossier des formes et images, sinon `~/.cache/blood-studio/assets` |

## Ordres, une ligne chacun, séparés par des tabulations

| Ordre | Effet |
| --- | --- |
| `part …`, `gone ID`, `copy DE ID` | Comme dans `docs/PLAY.md`, avec les mêmes numéros. |
| `block N X Y Z`, 9 nombres d'axes, `LX LY LZ R G B TRANSPARENCE [round]` | Le même bloc avec ses axes exacts. `round` : cylindre debout, pendant une partie. |
| `figure K …` | Une pièce d'un personnage, même suite que `block`. |
| `figures N` | Les pièces à partir de N disparaissent. |
| `started` | Le premier état du jeu est complet : ce qu'il n'a pas nommé disparaît. |
| `again` | Relire les fichiers qui manquaient. |
| `draw NUMÉRO CASE W H X Y Z LACET TANGAGE CHAMP SECONDES [POINTS]` | Dessiner dans la case 0 ou 1. Angles en degrés. POINTS : points de l'image pour un point de la fenêtre. |
| `board unboard bsize bgui bgone …` | Les `BillboardGui` et `SurfaceGui` d'une partie, comme le jeu les dit. |
| `mark fx emit clear look …` | Comme dans `docs/PLAY.md`. Une pièce `fK` est la `figure` K : la fenêtre remplace ainsi `@NOM`. |
| `press N X Y` | Quel bouton d'un de ces écrans est là ? X et Y vont de 0 à 1 dans la dernière image. |
| `point X Y` | Quel bouton et quelle liste d'un de ces écrans sont sous le pointeur ? |
| `pointer ELEMENT` | Montrer le bouton qu'un clic atteindrait ; 0 : aucun. |

## Réponses

| Réponse | Sens |
| --- | --- |
| `wants N` | N fichiers à lire. |
| `read FAITS TOTAL ABSENTS` | Où en est la lecture. Demander alors une nouvelle image. |
| `drawn NUMÉRO CASE W H MICROSECONDES` | L'image est dans sa case. |
| `canvas ID L H` | Pour le jeu : cet écran est vu à cette taille, `0 0` quand on ne le voit plus. |
| `pressed N ELEMENT DISTANCE DESSUS` | ELEMENT vaut 0 sans bouton. DESSUS vaut 1 s'il passe devant tout. |
| `pointed BOUTON DISTANCE DESSUS LISTE DISTANCE DESSUS` | 0 sans bouton ou sans liste. |
| `fresh` | Des écrans attendent encore : redemander la même image. |
| `fail RAISON` | Fin du programme. |

## BillboardGui et SurfaceGui

`boards.blood` dessine leur contenu, calculé par `studio/sim/existing_gui.blood`
pour la taille vue par la caméra. Un écran hors de la vue ne coûte rien. Un
écran n'est dessiné que s'il change, 24 au plus par image, dont 6 qui
deviennent seulement plus nets. Dans la vue d'édition, aucun jeu ne tourne :
ce programme ouvre `bloodstudio-luau` avec les écrans seuls, sans aucun script.

Essais : `tests/studio_boards.sh [DOSSIER]` pour ces écrans, `tests/studio_view.sh [DOSSIER]`, qui garde les captures dans DOSSIER.
Sans OpenGL sur la machine, il écrit `SKIP` : ce n'est pas un essai réussi.

## Sans carte graphique

Le dessin passe en rapide : pas de rayons du soleil, de profondeur de champ, de halo ni d'ombres portées. `BLOODSTUDIO_VIEW_WHOLE=1` garde l'image entière, plus lente ; `tests/studio_effects.sh` s'en sert.
