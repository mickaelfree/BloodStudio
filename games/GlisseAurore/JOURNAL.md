# Journal de Glisse Aurore

Des courses de traîneaux la nuit. Trois bêtes de lumière traversent le ciel : le Renard, la Baleine, le Renne. Chacune ouvre ses routes d'aurore au-dessus de l'eau noire, puis les referme en partant.

Fait le 1er janvier 2027, avec le studio tel qu'il est. Rien n'a été envoyé à Roblox, rien n'a été joué dans Roblox.

## Le jeu

| | |
| --- | --- |
| Dix premières secondes | on est déjà assis sur la grille, la Baleine passe au-dessus, le départ se compte tout seul |
| Cinq premières minutes | trois ou quatre courses, les premiers patins (60 Lueurs), la Crête (150) |
| Dix minutes | les patins de quartz (350), viser l'or, qui demande les routes |
| Le lendemain | la nuit appartient à une autre bête, qui reste plus longtemps : le meilleur chemin change ; cadeau et quêtes du jour |
| La glisse | le nez tourne d'abord, le traîneau suit ; une longue glissade remplit la lampe, qui pousse ensuite |
| Seul sur le serveur | un fantôme : son meilleur tour, ou le Veilleur à l'allure du bronze |
| Qui ne sait pas tourner | le guide (bouton, ou G) suit la glace ; il ne dépasse pas le bronze |

Direction tenue partout : papier sombre plié, glace, une seule lampe chaude. Aucun modèle, son ou image pris ailleurs que dans le studio.

## Ce qui est prouvé, et ce qui ne l'est pas

- Les trois pistes sont finies par le guide, avec les vraies touches et la vraie loi de la glisse : 47,3 s, 96,9 s et 89,1 s (`play/Lac`, `Crete`, `Gorge`).
- Les temps d'or et d'argent sont **calculés** à partir de ceux du guide. Aucune personne n'a couru : à régler avec de vrais joueurs.
- Les sons sont choisis et appelés, mais muets : les numéros Roblox sont vides.
- Les pédales du téléphone n'ont pas été vues à l'image.
- Un personnage soudé à une coque ancrée, la caméra et la fluidité sont à voir dans Roblox Studio.

## Les notes

| Outil | Réponse |
| --- | --- |
| `studio check`, `studio play` | tout passe, 14 parties |
| `studio ux` | 0 grave, 0 moyen, 0 léger |
| `studio api check` | aucun nom inconnu |
| `studio note` | 65 sur 100, barème 2 |
| `studio robot` | **pas fini** |
| `studio balance` | 1 h 29 de contenu pour un joueur régulier, sans compter les traînes, les lueurs ni les quêtes ; trop court pour un mois |

Les 35 points perdus : 15 pour le robot qui n'a pas fini ; 11 non mesurés, car des réglages ne sont plus ceux de la fiche ; 4 pour les sons sans numéro Roblox ; 3 pour le « sol nu », qui est l'eau ; 2 pour 64 blocs de trop, enlevés depuis.

## Les défauts du studio, du plus grave au moins grave

1. **Une carte courbe ne peut pas s'écrire.** `.scene` et `.place` ne tournent que par quarts (`turn 0` à `3`, `studio/scene/commands.blood`). La glace est donc dessinée par un script, `code/server/Glace.blood`.
2. **Un monde fait par script n'est pas compté.** `build/studio note games/GlisseAurore` répondait « carte presque vide : 4 objets visibles » et « 58 % du sol est nu » (8 points) pour un monde d'environ 7 000 blocs.
3. **`studio make` ne dessine pas le jeu que montre `studio film`.** Même partie, même instant : les coins sont des boîtes, plus de néon ni d'aurore, une partie de la piste manque. La vignette et l'icône sont inutilisables. Commande : `build/studio make games/GlisseAurore`, puis regarder `build/media/Thumbnail.png`. À la place : `build/studio film games/GlisseAurore Vignette --still 1.5`.
4. **`play` et `replay` se contredisent.** Même partie, même contrôle : « Départ dans 5 » pour l'un, « PARTEZ ! » pour l'autre, quand un script déplace un véhicule occupé. Contourné ici par `mine.Quiet` dans `Traineaux.blood` ; sans cette attente, `play/Retour.play` le montre.
5. **Le robot ne finit pas.** Une fois, `build/studio robot games/GlisseAurore` s'est arrêté à 300 s et l'a compté comme un défaut grave du jeu : « la partie s'est arrêtée sans rien dire ». Une autre fois, arrêté à la main après 24 minutes sans réponse, à côté d'autres outils. `studio note` enlève alors 15 points. Dire « pas fini » serait juste. Donc **le robot n'a pas validé ce jeu**.
6. **Une partie finie par `wait` est fausse sans raison.** `join Ana` puis `wait 30` donne `"ok":false`, `"failed":[]`, `"seconds":1.5` : l'attente finale est ignorée, et rien ne dit qu'il faut un contrôle.
7. **Les kits `zones` et `vehicule` ne vont pas ensemble.** Le bouton « Aller » déplace le corps par `PivotTo` : soudé au véhicule, il est parti à x = 4516 au lieu de 1500 dans le simulateur. Lu dans le code, pas lancé : une barrière ouverte ne l'est que chez son joueur (`ZonesScreen.blood:232`), alors que le serveur y cherche un mur pour le véhicule.
8. **Le kit `course` ne sait pas abandonner.** Passé la première porte, revenir sur la grille ne relance rien avant `Longest`. Il manque `Course.leave(player)`, ajouté ici. Et son contrôle de vitesse lit `WalkSpeed` : un véhicule passe les portes trop vite, d'où `Boost: 5`.
9. **Une `Frame` tournée est dessinée droite.** Deux cadres, l'un avec `Rotation 45` : l'image de `studio replay` montre deux barres horizontales. La flèche du kit `tutoriel` en est déformée.
10. **`race.Way(temps)` passe `race` en premier argument.** Une fonction rangée dans une table est appelée comme une méthode. `studio check` ne dit rien ; l'erreur arrive en jouant.
11. **`Owned_X` vaut 0 avant l'achat, et 0 est vrai en Luau.** `if player.GetAttribute("Owned_X")` donne tout à tout le monde. Ni `check`, ni `note` ne l'ont vu ; c'est une image qui l'a montré.
12. **`studio ux` demande `SelectionGroup`, que `.ui` refuse** : `line 16: unknown property SelectionGroup`. Il faut un script, `Manette.blood`.
13. **`studio film` ne connaît pas `Sit`.** Le pilote est debout et court sur place, même à l'arrêt.
14. **`studio add JEU kit1 kit2` répond « unknown command »** au lieu de dire : un kit à la fois. `studio ui`, `studio vfx` et `studio model` seuls font de même.
15. **Une fiche `course` avec `haies 0` écrit quand même « saute les haies ! »** dans les premiers pas.
16. **`article` exige un effet.** Un objet pour les yeux, comme les traînes, ne peut pas être dans la fiche ; `balance` ne le compte donc pas.
17. **Deux `studio replay` du même jeu en même temps** se gênent : réponses vides, sans erreur.

18. **`note` joue les parties pendant que le robot tourne.** Seules, les parties passent en 39 s ; dans `note`, « Luau: time limit exceeded » a enlevé 5 points, sans dire quelle partie.
19. **La première image de `studio mcp planche` est vide** : le monde fait par script n'est pas encore là.

## Ce qui a été long

- Une image de `studio replay` : 3 à 5 s. La bande-annonce en petit : 5 min, dont 47 s de montage.
- `studio mcp planche games/GlisseAurore Lac` : 3 minutes, pendant que d'autres outils tournaient.
- `studio play` ne joue pas une seule partie : il faut copier le jeu avec cette partie seule.
- `make game-tools` : 9 minutes sur quatre cœurs.

## Ce que le studio a bien fait

- Une fiche de 17 lignes donne un jeu qui tourne en une seconde.
- La loi du kit `vehicule` est la même chez le joueur et au serveur : la glisse s'est ajoutée à un seul endroit.
- `studio film` et `studio replay` montrent vraiment le jeu : la moitié des défauts d'ici ont été vus sur une image.

## Temps

Environ une heure et vingt minutes, et près de 100 appels d'outils. Les tokens ne sont pas connus de la session.
