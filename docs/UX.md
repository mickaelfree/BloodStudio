# Des jeux agréables à utiliser : le contrôle d'UX, en Blood

[Sommaire](../README.md#toutes-les-pages)

`docs/ECRANS.md` rend un écran beau. Ici, on vérifie qu'il est **facile à utiliser**, sur un nouveau jeu comme sur un jeu déjà lancé.

```
studio ux DOSSIER                 joue la partie, ouvre chaque menu, note chaque écran et dit quoi corriger
studio ux DOSSIER --images DIR    les mêmes écrans en images, défauts entourés, sur 6 appareils
studio ux DOSSIER --fix ECRAN     montre la correction du fichier ui/ECRAN.ui ; --write l'écrit
studio ux DOSSIER --etats         la même partie, vide, pleine, sauvegarde en panne, serveur muet, textes doublés
```

La partie est jouée par le simulateur (`docs/PLAY.md`), donc les écrans créés par des scripts comptent aussi.

## Ce qui est contrôlé

| Sujet | Règle de départ |
| --- | --- |
| Doigt | Cible de 44 points au moins, 8 points entre deux cibles. |
| Pouces | Rien d'important sous le joystick, le bouton de saut, l'encoche ou la barre de Roblox. |
| Lecture | Texte de 12 points au moins sur téléphone, contraste de 4,5 (3 pour un gros titre), rien de coupé, même en mots longs. |
| Charge | Peu de boutons à la fois pendant le jeu ; une action principale par écran, la plus visible. |
| Cohérence | Mêmes tailles, arrondis, couleurs et marges pour le même rôle ; fermeture toujours au même endroit. |
| Réponse | Chaque appui donne un signe en moins de 0,1 s ; attente, refus et manque d'argent sont expliqués. |
| Chemin | Nombre d'appuis pour acheter, équiper, vendre, fermer ; aucun menu sans sortie ; deux menus ne se couvrent pas. |
| Début | En 30 s, le joueur sait quoi faire : un but visible, une flèche ou un mot court. |
| Tous | Manette et clavier atteignent tout ; la couleur n'est jamais seule à dire quelque chose. |

Chaque défaut donne : l'écran, l'élément, la mesure, la règle, la correction. Une règle qu'on ne sait pas mesurer est dite « à regarder », jamais « bonne ». Une note seule ne veut rien dire : elle vient toujours avec ses défauts.
