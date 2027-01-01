# Animer un personnage Roblox, en Blood

[Sommaire](../README.md#toutes-les-pages)

But : écrire un mouvement en quelques lignes, le voir tout de suite sur un corps R6 et R15, le jouer dans le jeu. Ni Blender, ni capture vidéo, ni service payant. Les mouvements sont originaux.

```
studio anim DOSSIER                   la liste
studio anim DOSSIER NOM               contrôle le mouvement et dessine 12 moments, de face et de trois quarts
studio anim DOSSIER NOM --film        une image animée, build/anims/NOM.png
studio anim DOSSIER NOM --rbxm        un KeyframeSequence R6 et un R15 à ouvrir dans Roblox Studio
studio anim DOSSIER --neuf FICHE      un mouvement depuis « geste saluer » ; voir studio/anim/README.md
studio anim coach DOSSIER/anims/NOM.anim   relit chaque pose : défaut, instant, mesure, quoi changer
studio anim DOSSIER --planche              une pose par mouvement, en noir
```

DOSSIER a un dossier `anims/`. Un jeu neuf n'en a pas : regarder d'abord ceux du studio, `build/studio anim kits/mouvements`, et en copier un. Ajouter le kit `mouvements` à un jeu lui donne ces mouvements, pas leurs fichiers.

Tenir un outil, une poignée, une marche : les mots sont dans `studio/anim/README.md`. `studio anim DOSSIER --suite FICHIER` dessine ce qu'une partie a vraiment montré.

## Un mouvement est un fichier `anims/NOM.anim`

Des poses avec leur moment, dites avec les mots d'un corps : tourner le buste, poser ce pied ici, main vers ce point, lame dans ce plan. L'outil calcule les angles, les courbes entre les poses et la version R6 à partir de la R15 (le R6 n'a ni coude ni genou : le buste et le bassin compensent). Des repères nommés (`contact`, `pas`, `depart`) disent au jeu quand frapper, faire un bruit ou lancer un effet : ce sont les moments de `docs/ATTAQUES.md`.

## Ce que le contrôle refuse

- Un pied posé qui glisse, un pied sous le sol, un corps en équilibre impossible sans raison dite.
- Une main ou un pied qui saute d'un endroit à un autre en un instant.
- Une articulation au-delà d'un corps humain, un tour brusque entre deux images, un bras qui traverse le buste.
- Une boucle qui saute, un saut dont le corps ne suit pas une seule courbe de chute.
- Une arme qui frappe avec le plat de la lame.
- Une main à plus de 0,1 stud de ce qu'elle tient, un corps qui traverse ce sur quoi il monte.

## Dans le jeu

Roblox ne charge une animation que si elle est déjà envoyée. Son numéro est donc un réglage vide, et sans lui le kit `mouvements` joue le même fichier en écrivant `Motor6D.Transform` sur chaque client. Le serveur valide l'action et son rythme ; l'image du coup ne décide jamais des dégâts. Rien n'est envoyé sans l'accord du propriétaire.
