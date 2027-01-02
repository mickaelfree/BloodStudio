# HorlogeFolle : journal

On grimpe dans une horloge géante. La tour est un cadran : l'heure H est à H x 30 degrés, 14 studs plus haut que la précédente. Tout avance au même tic.

## Le jeu

| Moment | Ce qui se passe |
| --- | --- |
| dix premières secondes | un cadran de 176 studs sous les pieds, un balancier de 118 studs qui passe, trois rouages qui avancent d'un cran ensemble ; une phrase : « Tout avance au même tic : saute juste après ! » |
| cinq premières minutes | rouages, aiguilles, balanciers, pistons, grande roue ; premier achat |
| dix minutes | l'axe : quelqu'un sonne minuit, et **le temps s'arrête douze secondes pour tout le monde** ; qui grimpe encore passe sans danger |
| le lendemain | une autre heure du jour paie trois fois (point rouge du cadran), le cadeau suivant, trois quêtes, son meilleur temps à battre |

Cinq couleurs, chacune avec son sens (`code/shared/Palette.blood`) : nuit, le fond ; laiton, ce qui bouge ; émail, ce qui ne bouge pas ; vermillon, ce qui pousse ; lagon, le but.

| Fichier | Contenu |
| --- | --- |
| `maps/Horloge.scene` | ce qui ne bouge pas |
| `code/shared/Rouages.blood` | la place de chaque corps à chaque instant : changer une heure, c'est changer ses lignes |
| `code/server/Atelier.blood` | bâtit la tour et les corps |
| `code/client/Mecanisme.blood` | les fait tourner chez chaque joueur, pousse, dessine le cadran |
| `code/server/Minuit.blood` | tomber, sonner minuit, l'heure du jour, le meilleur temps |

## Ce que le studio a empêché, rendu long ou laid

Du plus grave au moins grave. JEU est `games/HorlogeFolle`.

1. **Un cylindre créé par un script est dessiné ovale par `studio film`**, 0,6 fois trop étroit, et l'ovale tourne avec lui. Commande : `studio film JEU Bande --still 4`. Cause : dans `studio/film/world.blood`, `Decor.new`, la pièce modèle garde la taille 4 x 1,2 x 2. Ajouter `place.set(id, "Size", "Vector3", "1 1 1")?` après `Shape` suffit, essayé sur une copie. Même boucle dans `studio/view/view.blood` et `studio/pret/live.blood`, pas essayées.
2. **L'icône et la miniature de `studio make` dessinent toute roue en boîte**, et la caméra ne peut ni entrer dans un lieu fermé ni viser un objet : ma première miniature était un mur vide. `studio film` sait tout cela, mais `.photo` ne sait pas prendre une image d'un film.
3. **Une partie avec `go` arrête `studio film`** : `join Ana`, `wait 2`, `go Ana 5 3 -12`, puis `studio film JEU --partie A` répond « Z is not a member of Vector3 », en accusant un script du jeu qui n'y est pour rien. Le joueur filmé ne peut donc pas être mis en haut d'une tour : ma bande-annonce ne montre personne après quatre heures, ni minuit sonné.
4. **Le robot accuse à tort.** Sur la version d'avant les ressorts à ramasser : deux `recompense-volee` graves, sans doute parce qu'il a pris le « 1/3 » du tutoriel pour le compte d'une quête et du cadeau (la quête affichait 1/1) ; et `bloque`, « plus rien à gagner », alors que remonter paie. Commande : `studio robot JEU --journal` au commit e9089b4. Les trois ont disparu quand la carte a eu des pièces, sans que les règles changent.
5. **La note dépend de la machine.** Le robot a 300 s d'horloge réelle. Si un autre programme tourne à côté, il est coupé et la note perd 15 points (61 au lieu de 87). Seul, il annonce alors `jeu-arrete`, « grave », sur un bouton pris au hasard : c'est lui qui s'est arrêté, pas le jeu.
6. **Un jeu dont beaucoup de pièces bougent coûte très cher au robot** : 12 s pour le jeu sorti de la fiche, 300 s pour celui-ci, presque tout dans `bloodstudio-luau --live`, qui redit chaque pièce bougée. J'ai allégé le jeu (un disque sur son axe n'est plus déplacé, un corps arrêté ne coûte rien) : 2,4 s puis 1,05 s par minute de jeu, et 220 s pour le robot.
7. **Le générateur d'obby n'a qu'une forme : une ligne droite et plate.** `epreuve` ne connaît ni monter, ni tourner, ni pièce qui bouge. Carte, rouages, chute et mécanisme sont écrits à la main, environ 600 lignes. Le kit `obby` ramène le joueur 25 studs sous l'étape **la plus basse** : dans une tour, on tomberait tout en bas.
8. **Changer une phrase du tutoriel coûte 11 points.** `TutorielSettings.Steps` compte comme un réglage de la fiche ; la note dit « les trente jours seraient ceux d'un autre jeu ». La fiche n'a pas de mot pour cette phrase. J'ai gardé « Saute jusqu'à l'arche ! » et construit des arches.
9. **Piège muet du Blood exact** : `for side in [-1, 1]` donne 1 puis 2, le rang et non la valeur ; il faut `for (_, side) in`. Ni `check`, ni `api check`, ni `note` ne le disent. Mes toits de coucous étaient à l'envers.
10. **`studio balance` ne regarde pas la vraie montée.** Il compte moins d'une minute par montée pour un régulier, et « 20 pièces sur le chemin » quoi que la carte contienne. Ici une montée dure plutôt cinq minutes, d'après mon estimation. Ses prix feraient attendre le premier œuf un quart d'heure.
11. **Une `.scene` n'a que des blocs droits** : ni cylindre, ni rotation autre qu'un quart de tour, ni pente. Rien de rond ne peut être une carte que l'on ouvre et modifie ; il faut un script, et `studio desk` ou `state` n'en voient rien avant de jouer.
12. **Aucun son d'horloge** : ni tic, ni cloche, ni carillon dans les 98 sons. Et un fichier `.sound` ne connaît que 7 `preset` : les 98 sons du catalogue n'y sont pas accessibles.
13. **Les kits gardent leurs couleurs dans leurs écrans et leurs scripts.** Pas de palette à un endroit : 30 couleurs à remplacer dans 11 écrans et 6 scripts, et ces fichiers ne recevront plus les corrections sans fusion.
14. **La flèche du tutoriel** est faite de barres tournées, et `Rotation` n'est pas dessiné dans les films : on voit une forme gênante. Remplacée ici par des marches droites.
15. **Toutes les fenêtres des kits laissent sortir la manette**, et aucun bouton n'y est choisi à l'ouverture. Réparé ici par `code/client/Manette.blood`, qui peut devenir un morceau du kit `menu`.
16. **`studio lang`** ne relève pas un texte passé par `task.spawn(say, "…")`, et relève des mots internes jamais montrés (`Kind: "Balancier"`).

Ce qui a très bien marché : `studio game` refait le jeu sans toucher à un fichier changé ou supprimé ; `play` en deux secondes ; `film --still` ; `ux` ; `api check`, sans une fausse alerte.

## Chaque point perdu, et sa raison

Note : 88 sur 100, barème 2. Boucle 20/20, début 12/12, écrans 13/13, beauté 12/12, vitesse 5/5, oublis 7/7. Le jeu sorti d'une fiche semblable, sans rien changer, avait 83.

| Perdu | Raison |
| --- | --- |
| 4 retour, 4 rythme | les prix proposés viennent d'une montée de moins d'une minute (point 10). Les miens visent le premier achat vers quatre minutes et l'œuf après le premier minuit. À régler sur de vrais joueurs. |
| 4 sons | aucun son n'a de numéro : rien n'est envoyé à Roblox. `tic`, `tac` et `carillon` sont déjà appelés au bon moment ; leurs fichiers restent à faire (point 12). |

## Regardé

- `vues/douze-vues.jpg` : douze moments (`films/Vues.film`). `vues/ecrans.jpg` : chaque écran sur un petit téléphone.
- Bande-annonce : 21 s, 1920 x 1080, `films/Bande.film`, regardée à raison de 25 images sur toute la durée.
- **Ces images et ce film sont faits avec la correction du point 1**, sur une copie du studio. Avec le studio d'aujourd'hui, les roues y sont ovales.
- L'icône et la miniature de `studio make` restent laides (point 2).

## Pas prouvé

- Rien n'a été joué dans Roblox. À essayer d'abord : un joueur debout est-il bien porté par un rouage, un piston, un tapis ? Le simulateur ne pousse pas les personnages ; le jeu compte sur la vitesse des pièces ancrées, déplacées chez chaque joueur.
- Être poussé par un balancier, la barre ou un coucou : même raison.
- Le robot a fini la montée, et le joueur du film a sauté de pièce en pièce jusqu'à la grande roue. Aucun humain n'a grimpé : la difficulté n'est pas connue.
- Personne n'a écouté le jeu. Aucune mesure sur un vrai téléphone ; `note` signale une image à 278 932 instructions dans `Mecanisme`.

## Coût

53 minutes environ, dont huit pour le film et près de vingt pour les passages du robot. Environ 75 appels d'outils. Tokens : non connus.
