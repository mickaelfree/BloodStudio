# Kit `course`

Une grille `Grille_ID`, des portes `Porte_ID_1`, `Porte_ID_2`… dans l'ordre, des blocs `Turbo_`. Les circuits et les textes sont dans `CourseSettings` ; les fonctions du module, en tête de `code/server/Course.blood`.

**En véhicule** : une course se court aussi en conduisant, avec le kit `vehicule` ou un autre. Deux attributs du joueur suffisent, les mêmes des deux côtés :

- `Boost`, écrit ici pendant `BoostSeconds` quand il passe sur un `Turbo_` : combien de fois plus vite. Qui fait avancer le véhicule le lit.
- `DriveSpeed`, écrit par le kit du véhicule : la vitesse qu'il peut atteindre, en studs par seconde. Une porte passée plus vite que cela ne compte pas. Sans lui, c'est la vitesse de marche.

Une porte d'un stud d'épaisseur est vue même à cent studs par seconde : le chemin entre deux regards est contrôlé, pas seulement la place.
