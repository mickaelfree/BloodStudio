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
| `draw NUMÉRO CASE W H X Y Z LACET TANGAGE CHAMP SECONDES` | Dessiner dans la case 0 ou 1. Angles en degrés. |

## Réponses

| Réponse | Sens |
| --- | --- |
| `wants N` | N fichiers à lire. |
| `read FAITS TOTAL ABSENTS` | Où en est la lecture. Demander alors une nouvelle image. |
| `drawn NUMÉRO CASE W H MICROSECONDES` | L'image est dans sa case. |
| `fail RAISON` | Fin du programme. |

Essais : `tests/studio_view.sh [DOSSIER]`, qui garde les captures dans DOSSIER.
Sans OpenGL sur la machine, il écrit `SKIP` : ce n'est pas un essai réussi.
