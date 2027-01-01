# Journal du Dernier Phare

Le jeu, puis ce que le studio a empêché, rendu long ou laid. Chaque défaut a sa commande ; `JEU` est un jeu neuf fait d'une fiche, sauf mention.

## Le jeu

**Une ombre dans le noir ne sent presque rien : un coup y vaut un tiers. Il faut la mettre dans la lumière.** Trois lumières : sa lanterne (l'huile baisse la nuit, et revient près du phare), le fanal du charpentier, le faisceau du phare. Le faisceau brûle ce qu'il touche et raccourcit quand le phare est blessé.

| Moment | Ce que le joueur vit |
| --- | --- |
| 10 secondes | la grève, le phare devant lui, le faisceau qui balaie le ciel ; des braises sur le chemin |
| 5 minutes | un rôle pris à un gardien, deux nuits, la première lame |
| 10 minutes | la troisième nuit et ses Noyées, puis la porte des Épaves |
| demain | le cadeau, les quêtes du jour, sa plus longue veille, la Grande Marée à la cinquième nuit |

- **Rôles** : vigie (grande lumière, Éclat), harponneur (Harpon à 60 studs), charpentier (répare, plante un Fanal).
- **Direction** : tout est encre, ardoise et os ; seule la lumière a une couleur, braise. Cela vaut pour la carte, les ombres, les tenues et les écrans.
- **Fait ici** : `Phare`, `Tour`, `PhareVue`, trois tenues, quatre créatures, cinq modèles, la carte. Le reste vient des kits, réglés et repeints.
- **Changé dans des kits** : `Nuit.mend` et un boss sans le kit `vagues` (`Nuit.blood`) ; le corps et la lumière des ombres (`EnnemisScreen.blood`) ; la place du but, de l'heure et des mots (`ZonesScreen`, `NuitScreen`, `TutorielScreen`).

### Notes et durée

| Contrôle | Résultat |
| --- | --- |
| `studio check`, `studio api check`, `studio play` | tout passe, 14 parties |
| `studio ux` | 0 grave, 0 moyen, 0 léger |
| `studio robot`, lancé par la note | aucun défaut |
| `studio note` | 75 sur 100, barème 2, machine au repos |

Les 25 points perdus : 10 à tort sur la carte (voir « Ce qui trompe »), 11 que `balance` ne mesure pas, 4 pour les sons, muets tant que leurs fichiers ne sont pas envoyés à Roblox par le propriétaire. Le jeu n'a jamais été essayé dans Roblox ni sur un vrai téléphone, et personne n'a écouté les sons.

Fait en une heure environ, et une centaine de commandes ; les tokens ne sont pas connus.

### Refaire la carte

`monde.world` donne le relief. Ensuite les couleurs de `maps/Ile.scene` et des modèles `Borne1`, `Cabane`, `Epave` ont été passées en encre et os, et `Porte_Epaves` renommé `Wall_Epaves`. `studio world games/DernierPhare` garde donc ces fichiers.

### Les nuits, mesurées

Un faux joueur seul, qui tourne autour du phare et frappe trois fois toutes les cinq secondes : nuits 1 et 2 tenues avec les trois rôles, nuit 3 avec le harponneur, et le charpentier au deuxième essai. Sans rien faire, la nuit 1 se joue à peu : tenue une fois, perdue une autre.

## Ce que le studio a empêché

1. **`studio film` et le kit `heros`.** L'acteur garde son corps rouge et jaune, la tenue est dessinée à côté ou par-dessus. `studio film games/DernierPhare Bande --still 1` avec un joueur à l'image ; `studio replay` le montre aussi dès que le joueur marche. Cause probable, écrite dans `kits/heros/README.md` : le simulateur ne fait pas suivre un morceau soudé. La bande-annonce montre donc l'île, les gardiens et les ombres, pas de joueur de près.
2. **`studio film` s'arrête sur des ordres que `studio play` accepte.** `go Ana 0 5 -5` : « Z is not a member of Vector3 ». `use Ana NuitReparer` (un ProximityPrompt par son nom) : « has no part to touch ». Contournement : `use` avec le nom du bloc.
3. **La fiche refuse `nuit`** : « attend le kit nuit, qui n'est pas encore dans le studio ». Le kit est là : `studio add JEU nuit`. `studio game FICHE JEU` avec la ligne `nuit La ruche vie 200 jour 180 duree 90`.
4. **Le réglage `Ennemis` de `HerosSettings` n'est lu par personne.** Il promet de dessiner un ennemi avec une créature. `grep -rn "Settings.Ennemis" kits` ne trouve rien. Le dessin a été écrit ici.
5. **`studio world` et le kit `zones` ne se parlent pas** : l'un nomme la porte `Porte_Epaves`, l'autre attend `Wall_Epaves`. Une porte de trois blocs reçoit trois enseignes superposées.
6. **Repeindre un repère casse la carte.** Changer seulement les lignes `paint` de `models/Cabane.scene`, puis `studio world JEU` : `"ok":false`, le lieu Cabane n'est plus atteint, `reperes` est vide.
7. **Un modèle à soi sur un lieu est enterré.** `lieu Cotes nord-ouest rayon 16 modele Cotes` le pose à Y -4, le sol est à 8. Il a été posé à la main.
8. **`open Ana Boutique` ne marche qu'une fois.** L'ouvrir, la fermer, l'ouvrir : « Boutique.Panel.Close is hidden ». Le serveur réécrit la même valeur, rien ne part chez le joueur. Contournement : `click Ana Menu.Open`, puis la tuile.
9. **Aucun bloc rond ni penché dans une carte `.scene`.** Un phare rond demande un script (`Tour.blood`) ; on ne le voit pas dans `studio world --vue`.

## Ce qui trompe

1. **`studio note`, 10 points à tort sur une carte de `studio world`.** « 98 % du sol est nu » compte la mer. `Epave` et `Cabane` sont « posés nulle part » alors que `maps/IleDecor.place` les pose ; la commande proposée les met à -708, dans l'eau.
2. **`studio note` dépend de la charge de la machine.** Le même jeu a eu 60 avec d'autres essais en route, 75 seul : « le robot n'a pas fini, 300 s au plus », 15 points. Une autre fois : « Luau: time limit exceeded », 10 points.
3. **`studio balance` ne connaît que la fiche** : ni nuit, ni prix changés à la main, ni quêtes. 4 ennemis battus en 30 jours sur ce jeu, 25 sur la même fiche sans la carte. La note en déduit « balance ne sait pas jouer ce jeu » et garde 11 points.
4. **Sur la fiche seule, tout est acheté en moins de deux minutes** : les quêtes donnent plus que le combat (228 braises gagnées, 750 dépensées). `studio balance FICHE`.
5. **Une partie sans `expect` est `"ok":false` sans un mot** : `failed` et `errors` sont vides. Une partie de `join` et `wait` suffit.
6. **`studio ux` et `studio note` demandent `SelectionGroup`, le langage `.ui` le refuse** : « unknown property SelectionGroup ». Il a fallu un script.
7. **Le robot dit « payé 5 Braises, rien de reçu » pour une réparation du kit `nuit`.** La vie revient pourtant (`play/Reparer.play`). Le jeu compte maintenant les points réparés sur le joueur, et une quête les paie.

## Ce qui est long

| Commande | Temps | Pourquoi |
| --- | --- | --- |
| `studio note` | 3 min 55 à 4 min 43 | il relance tout, robot compris |
| `studio robot` | 3 min 37 | 1700 secondes de jeu |
| `studio balance` après une hausse des prix | plus de 3 min, arrêté | rien ne borne la recherche, aucune ligne avant la fin |
| `studio mcp planche`, douze images | 1 min 40 | |
| `studio replay --at 4` sur une partie de 130 s | 57 s, 134 Mo | il enregistre toute la partie, et une page de 97 Mo |
| `studio make`, sans compter le reste | 2 min 03 | |
| `studio film Bande --rapide`, 15 s de film | 2 min 28 | deux autres essais tournaient |
| `studio film --still` sur une partie longue à deux | 62 s | la partie est rejouée pour chaque image ; 5 s sur une partie courte |

## Ce qui est laid

- **`studio make` rate la miniature et l'icône d'une île de `studio world`.** La vue cadre la mer de 1488 studs : le phare fait vingt points de haut, sous un ciel bleu vif qui n'est pas celui du jeu. `distance` refuse moins de 0.2. La vraie miniature vient de `studio film games/DernierPhare Vignette --still 2`.
- **Tous les kits sont roses et ronds.** Les mots de `studio theme` ne donnent pas un style à soi : une quarantaine de couleurs, 2 polices et des coins ont été changés par un script de remplacement dans 11 fichiers `.ui` et une dizaine de scripts, où des couleurs sont écrites en dur. Il manque une palette du jeu, dans un fichier.
- **`replay` et `film` dessinent toutes les polices en Inter** : `GrenzeGotisch` et `Merriweather` ne se voient pas, alors que les fichiers sont dans `studio/ui/fonts`.
- **`Rotation` est ignorée dans ces images** : la flèche du tutoriel y devient trois doigts.
- **Un Neon orange devient jaune** au rendu ; il faut le choisir plus rouge.
- **`studio perso --images`** coupe la tête des grandes créatures.

## Ce qui a bien aidé

`studio world` (une île prouvée en 0,2 s), `studio perso`, les messages de `studio check` (« « trait » est un mot réservé : écrire trait_ »), `studio play --count`, `studio ux` (de 2 défauts graves à zéro), et `replay --object`, qui dit quelle ligne a changé un objet.
