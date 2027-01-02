# Équilibre d'un jeu

Joue trente jours d'un jeu fait par `studio game`, pour trois joueurs, dit ce qui ne va pas et propose des prix.

```sh
build/studio balance games/NOM              # ou une fiche seule
build/studio balance games/NOM --write      # écrit les prix dans la fiche, puis : build/studio game games/NOM
build/studio balance games/NOM --contenu    # quoi ajouter pour une soirée, une semaine, un mois
build/studio balance games/NOM --contenu semaine --write   # écrit ces lignes et leurs prix
build/studio balance games/NOM --compare    # la même visite, jouée dans le vrai jeu
build/studio balance games/NOM --json
build/studio balance games/NOM --sans-parties   # sans jouer les parties du jeu : plus court
```

- **Huit genres** : simulateur, tycoon, obby, course, combat, tir, gestes, naval, et les variantes de `studio variant`, à pied ou en engin, avec ou sans arme.
- **Deux genres dans un jeu** : chaque moitié a ses lieux et ses règles, tout partage la bourse. Le joueur va là où l'argent vient le plus vite ; les machines tournent pendant ce temps. Le rapport dit combien de temps il passe dans chaque moitié.
- **`ameliorations` et `rebirth`** sont joués dans tous les genres. Un niveau est pris quand il coûte moins d'une minute de gains. Une renaissance vient quand tout est acheté une fois.
- **`arbre`** : un nœud s'ouvre quand ceux d'avant le permettent et qu'il coûte moins de quelques minutes de gains. Le rapport dit combien s'ouvrent, et le dernier.
- **`sac`** : le sac se remplit, le joueur marche au marchand, vend, agrandit son sac. Le rapport dit combien de ventes, et quelle part du temps passe à marcher.
- **`nuit`** : chaque nuit est défendue, seul. Le rapport dit ce qu'elle rapporte par minute, et combien d'assaillants viennent seul et à deux.
- **`tir`** : un joueur et des adversaires dans la vraie arène, avec couverts, visée et rechargement.
- **`gestes`** : les lignes `action`, `porter`, `remplir`, `propage` et `change`, lues dans `ActionsSettings` du jeu, avec leur durée, leur outil, leur retour et leur gain. Le joueur prend l'outil, le remplit, marche jusqu'à ce que le bouton de la chose soit celui qui s'affiche, le tient, et fait autre chose en attendant ce qui repousse. Une prise (`moment`) attend de 1,5 à 4 secondes, comme le kit, puis le temps de voir et d'appuyer ; une sur douze, quarante ou quatre cents est ratée selon le joueur (choix, pas mesure). Des gestes dans un `simulateur` ou un `combat` comptent comme une moitié de plus du jeu.
- **Un mur** : le premier moment où rien de nouveau, ni achat, ni nœud, ni renaissance, ne vient pendant plus de trois visites. Avec `rebirth`, le rapport rejoue aussi le mois de qui renaît dès qu'il peut, et compare au jour 10 et au jour 30.
- **Une fois** : les `codes`, les amis et les tenues ne sont pas joués dans le mois. Le rapport dit ce que chaque code vaut en temps de jeu, et ce que coûtent toutes les tenues. Le mot d'un code n'est jamais écrit.
- **Les cartes** avec arcs, pentes, boules, murs penchés, formes et virages sont celles du jeu, posées par le même paquet `scene` que la place.
- **Rien n'est une moyenne.** Chaque marche, coup, retour d'objet, course, chute, vague, butin, œuf et achat est joué, avec la vraie carte et les réglages des kits. Trente jours : moins d'une seconde d'ordinaire, 3,5 au plus lent (deux genres avec combat).
- **Même fiche, même réponse.** Les œufs ont une graine fixe. Quatre autres tirages donnent la fin du contenu au plus tôt et au plus tard.
- **`--minutes N`** : avec `--compare`, N minutes au lieu de 10, 180 au plus, jamais plus qu'une visite.
- **La cible** (`targets.blood`, en tête du fichier), pour qui découvre le jeu sur Roblox : premier achat avant 1 minute, deuxième lieu entre 5 et 12 minutes, tout acheté pas avant 1 h 30. Le deuxième lieu est une zone, un circuit, ou le premier bâtiment d'un terrain ; un obby et une arène n'en ont pas. Un débutant est jusqu'à deux fois plus lent que le régulier, qui a donc moins : premier achat vers 27 s, deuxième lieu vers 6 min 30. Ensuite chaque attente double au plus, ou triple si le jeu finirait avant 1 h 30, et s'arrête à 40 minutes. Quand il y a trop peu à acheter, des prix n'y suffisent pas : le rapport renvoie à `--contenu soiree --write`.
- **`--write`** change seulement les nombres après `prix`, et seulement si tous les temps arrivent dans la cible. Sinon : rien n'est écrit, statut 2. Le refaire ne change plus rien. Une variante refuse : ses prix sont ceux du premier jeu. Sur un terrain, un bouton ne coûte jamais moins cher qu'un bouton d'avant, dans l'ordre de la fiche.
- **Le vrai jeu d'abord.** Prix, gains, ennemis, circuits, étapes, quêtes, pièces, et toutes les cartes de `maps/` sont lus dans le jeu ; la fiche ne sert qu'à ce qui manque. `reglagesLus` dit ce qui a été changé à la main et lu ; `reglagesChanges`, ce qui change le mois et que personne ne lit. Une phrase, une couleur ou le tutoriel ne comptent pas. Des prix écrits à la main dans le jeu : `--write` refuse et nomme le fichier.
- **`duree`** : `trop court` (tout est acheté en moins d'une heure et demie de jeu), `trop long` (plus d'une visite sans rien de nouveau, ou un achat jamais obtenu), `bon`, ou `vide`, pour le joueur régulier.
- **Machine occupée, mêmes octets.** Rien n'est coupé au temps : ce qui limite le travail est compté dans le jeu (quatre parties, quinze minutes de jeu chacune). Une machine chargée répond plus tard, et dit la même chose.
- **Jamais un écran muet.** Après 10 secondes, puis toutes les 10, il dit sur la sortie d'erreur ce qu'il fait.
- **Couper, si on le demande.** `STUDIO_BALANCE_SECONDS=30` arrête tout à 30 secondes et donne ce qu'il sait : `RÉPONSE PARTIELLE`, ou `partiel` en JSON ; une partie de `play/` coupée porte `coupee` et ne compte pas. Cette réponse-là dépend de la machine.

## Constats

| Code | Sens |
| --- | --- |
| `impasse` | un achat jamais obtenu en trente jours |
| `attente` | plus d'une visite entière sans rien de nouveau |
| `fin` | tout est acheté avant la fin du mois |
| `vide` | rien ne s'achète |
| `monnaie` | une monnaie qui ne paie rien |
| `inutile` | un article battu par un autre, pas plus cher |
| `zone` | une zone qui ne rapporte pas plus que celles d'avant |
| `dominante` | presque tout l'argent vient d'un seul objet |
| `mur` | plus de trois visites de suite sans achat, nœud ni renaissance, avec le jour où il commence |
| `code` | un code cadeau achète la moitié du jeu ou plus |
| `écart` | bien jouer fait finir au moins deux fois plus vite |
| `robux` | un produit en Robux achète tout, ou remplace plus d'une visite |

## En mer

Le capitaine quitte le port, coule les navires d'une flotte l'un après l'autre, rentre quand le combat suivant lui laisserait moins de 30 % de sa coque, et achète au port. Les canons, leur recharge, la réparation, les retours des flottes et des caisses sont ceux de `NavalSettings`. La part des obus qui touchent vient de capitaines aux touches, un quart d'heure dans le vrai jeu :

| Le même navire des deux côtés | Coulés en 14 minutes | Calculé |
| --- | --- | --- |
| barque contre 2, `facile` | 16 | entre 10 et 24 |
| voilier contre 3, `normal` | 11 | entre 7 et 16 |
| frégate contre 3, `normal` | 7, et 8 fois coulée | pas dans l'épreuve |
| croiseur contre 3, `normal` | 1, et 7 fois coulé | 0 |
| cuirassé contre 2, `difficile` | 1, et 9 fois coulé | 0 |

Ce capitaine est un programme, qui vise juste et manœuvre mal : un vrai joueur peut faire mieux avec un grand navire.

- Un navire qui ne rapporte pas plus que le précédent, une flotte que personne n'a intérêt à chasser ou que personne ne bat, sont dits.
- Un navire coûte toujours plus que le précédent : le chantier ne vend pas en arrière.
- `--contenu` ajoute un navire et la flotte qu'il est le premier à battre, jusqu'à 12 navires, 8 flottes et 20 ennemis.
- **Supposé** : les navires s'achètent dans l'ordre ; les capacités (`Skills`) ne sont pas comptées. `--compare` répond pourquoi il ne sait pas tenir la barre.

## Ce que le mois ne sait pas jouer

Une marée, une horloge : un script du jeu qui donne de l'argent ou change les coups est nommé (`scriptsInconnus`). Le mois joue le reste, et les gains sont alors **vus** :

- Quatre parties de `play/`, les plus longues qui ne se donnent pas d'argent, et celles qui chronomètrent un circuit, sont rejouées sur une copie, avec un regard sur la bourse après chaque geste. Cadeaux, quêtes et sommes offertes sont ôtés. `vu` donne les gains par minute.
- Sans `studio.fiche`, tout vient de là, et de la marche du robot.
- Un obby qui tourne ou dont un script fait les marches est mis à plat, de point de retour en point de retour. Ses marches sont celles que touche une partie, sinon des sauts faisables : le rapport compte les deux.
- Une course a le temps qu'une partie vérifie (`@Best_CIRCUIT`), et les pièces qu'elle a ramassées. Un article la raccourcit selon la table du jeu (`Usual`, puis `Id` et `Speed`).

| Jeu | Avant | Maintenant |
| --- | --- | --- |
| `DernierPhare` | aucune réponse en 100 s | 7 s : 412 ombres battues par le régulier, contenu fini en 23 min ; 25,8 Braises par minute vues dans `Veille` |
| `HorlogeFolle` | carte de la fiche, 20 pièces | 2 s : sa tour, 24 pièces, 39 marches lues et 4 supposées |
| `GlisseAurore` | circuits de la fiche, sans traînes | 8 s : 47, 97 et 89 s vues, 30 lueurs sur 36 au premier, trois traînes ; fini en 3 jours et non 2 |
| `ForgeDesAbysses` | 13 réglages dits perdus | 3 s : 1 seul pas lu ; `Eau.blood` nommé |
| `CoinRush` | refusé | 1 s : 4,4 pièces par minute, par le robot |
| les onze fiches de `tests/game` | | les mêmes achats aux mêmes instants |

## Quoi ajouter

Un prix seul fait attendre. `--contenu` propose des lignes de fiche : zones avec leurs objets ou ennemis, articles, œufs, machines, circuits, et `avec ameliorations` pour de petits buts en chemin. Elles sont ajoutées une par une, chacune plus forte que la dernière, puis tout est joué et les prix sont trouvés comme les autres.

Trois durées, en temps de jeu du joueur régulier : une soirée (1 h 30), une semaine (7 visites d'une heure), un mois (30). Un jeu « tient » tant que chaque visite d'une heure apporte un achat nouveau ou une renaissance.

| Jeu | Aujourd'hui | Prix seuls | Avec des lignes |
| --- | --- | --- | --- |
| `RoyaumeMine`, une semaine | 3 min 42 | 2 h 58 | 8 h 03, 12 ajouts |
| `SkyJump`, une semaine | 1 min | 6 min | 7 h 52, 15 ajouts |
| `TycoonImpasse`, une semaine | 2 min | 3 min | 8 h, 17 ajouts |
| `SweetSpace`, un mois | 27 s | 6 min | 24 h environ, 31 ajouts : une fiche n'en tient pas plus |

- Soirée et semaine sont atteintes dans les seize fiches de `tests/game` et `tests/balance`. Le mois ne l'est dans aucune : une fiche tient 8 zones, 20 articles et 6 œufs. Le rapport donne alors la durée la plus longue trouvée, de 11 à 29 heures selon le genre.
- `--write` seul n'ajoute jamais de ligne. Avec `--contenu DURÉE`, il écrit lignes et prix ensemble ; sans durée, c'est la semaine. Le refaire ne change plus rien, et `--write` seul non plus.
- Les noms sont simples et se changent. Les nombres sont ceux qui ont été joués.
- De 1 à 24 secondes pour les trois durées : c'est pourquoi rien n'est cherché sans `--contenu`.
- Un débutant, dix minutes par jour, ne finit pas le contenu d'une semaine en trente jours : la visite d'une heure n'est pas la sienne.

## Sauts d'un obby

Un saut rate selon sa place : largeur du trou, hauteur, taille de la dalle, temps qu'elle reste. Les mains sont supposées (`targets.blood`), donc les étapes sont seulement classées, de la plus dure à la plus facile, avec la plus petite marge en studs. Le rapport joue aussi vingt tours entiers. Trois copies de `SkyJump`, dalles de 6,4, 4 et 2,4 studs : 9, 13 et 61 chutes par tour pour le régulier, et le même ordre pour les deux autres. Aucun kit n'a de piège qui se déplace : seuls la lave et les dalles qui clignotent sont jugées.

## Achats en Robux

Lus dans `ProduitsSettings` du jeu : ce que chaque produit achète, le temps de jeu qu'il remplace, et ce qu'un passe fait gagner. Leur prix en Robux n'est pas lu : rien ne dit s'il est juste.

## Les choix

Profils, mains des joueurs et temps voulus sont dans `targets.blood`, chacun avec sa raison. Ce sont des points de départ, pas des vérités. Les prix sont réglés pour le joueur régulier, avec le premier tirage d'œufs ; le rapport dit ce qu'ils donnent aux deux autres, et avec combien de tirages ils restent justes.

## La preuve

`--compare` ouvre le jeu dans le simulateur. Un joueur y suit les mêmes envies, mais lit dans le jeu sa vitesse, les blocs cassés ou revenus et l'argent affiché. Le rapport donne l'écart à chaque achat.

| Jeux comparés, trois joueurs, dix minutes | Argent | Temps |
| --- | --- | --- |
| les onze fiches de `tests/game`, et sept après `--write` | égal | 0,5 % au plus |
| les cinq de `tests/balance`, après `--write` | égal | 0,4 % au plus |
| fiches tirées au hasard : 61 simulateurs riches, 6 de chaque autre genre | égal | 0,1 % au plus |
| `ameliorations` : mine, filon, obby, combat | égal | 0,4 % au plus |
| `rebirth` : mine et tycoon, jusqu'à sept fois en dix minutes | égal | 0,4 % au plus |
| deux genres : tycoon et combat, course et tycoon, obby et mine, tycoon et mine | égal | 0,0 % |
| huit fiches après `--contenu --write` | égal | 0,5 % au plus |
| `tir` : `DuelDesDocks`, `NeonTeams`, quatre minutes | égal | voir plus bas |
| `sac` : seul, et avec animaux, butin et deux monnaies | égal | |
| `arbre` : simulateur, avec `ameliorations` et `rebirth`, combat | égal | |
| `nuit` : seule, et avec arène et boss | égal | |
| `gestes` : pompiers, pêche, zoo, livraisons, ferme ; dix minutes, trois joueurs | égal 14 fois sur 15 | la ferme, débutant : 8 pièces d'écart sur 1 889, quand une mauvaise herbe pousse plus près pendant le geste |
| carte en arcs et portes tournées ; murs penchés, pentes et boules | égal | |
| `RucheDesVents`, sac et vent, cinq minutes | égal | |
| six variantes : bateau, vaisseau, canon, laser ; simulateur et combat | égal | 0,0 % |

`tests/balance` a un jeu par genre avec un défaut mis exprès. Le défaut est vu, puis les prix proposés l'enlèvent. Dans `CourseFin`, le contenu dure plus de dix fois plus longtemps, mais finit toujours avant le mois : des prix seuls n'y suffisent pas.

Une comparaison dure de 2 à 28 secondes : le simulateur joue 60 images par seconde, et c'est lui qui prend le temps.

La partie jouée est une copie où la bourse s'écrit avec tous ses chiffres, et où la scène du boss (kit `cinematique`, 4 secondes, une fois) est coupée : le mois ne la compte pas.

Dans un `tir`, le vrai jeu dit qui touche qui, et le calcul refait les sommes : les sommes prouvent les gains, pas le rythme. Le rythme vient de onze arènes jouées deux fois quatre minutes par chacun des trois joueurs (`DuelDesDocks` : trois fois). Éliminations par minute, jouées puis calculées :

| Arène | Débutant | Régulier | Optimisateur |
| --- | --- | --- | --- |
| `DuelDesDocks` | 2,54 / 2,57 | 4,14 / 3,84 | 6,03 / 5,32 |
| chacun pour soi, 2 combattants | 2,38 / 1,96 | 3,00 / 2,85 | 3,88 / 3,83 |
| 3 combattants | 2,88 / 2,57 | 3,50 / 3,84 | 5,25 / 5,32 |
| 5 combattants | 4,50 / 3,05 | 4,88 / 4,65 | 6,25 / 6,59 |
| 3, adversaires faciles | 3,88 / 2,91 | 5,50 / 4,24 | 5,50 / 5,71 |
| 3, adversaires difficiles | 2,12 / 2,00 | 2,75 / 3,11 | 5,38 / 4,53 |
| équipes de deux, normales | 2,00 / 2,57 | 3,62 / 3,84 | 4,00 / 5,32 |
| équipes de deux, faciles | 3,25 / 3,06 | 3,38 / 4,43 | 6,38 / 5,90 |
| zone, normale | 2,12 / 2,57 | 3,50 / 3,84 | 5,12 / 5,32 |
| zone, facile | 1,88 / 3,06 | 4,62 / 4,43 | 7,62 / 5,90 |
| arme précise, 3 combattants | 1,88 / 1,31 | 3,00 / 2,83 | 3,62 / 4,77 |
| arme proche, 3 combattants | 2,12 / 2,04 | 3,38 / 3,36 | 2,88 / 5,34 |

Une seule partie de quatre minutes s'en écarte d'un tiers. Les plus grands écarts restent l'arme proche dans de bonnes mains, et le débutant face à des adversaires faciles. Dans une zone, les mains de la comparaison chassent sans chercher la zone : un vrai joueur la tiendrait mieux.

Ce que cela ne prouve pas :

- **Un jeu qui a ses propres règles s'en écarte.** `DernierPhare` : mêmes sommes pendant 14 à 25 secondes, puis `Phare.blood` remplace les coups du kit, les affaiblit dans le noir et brûle de l'huile : l'écart reste. `ForgeDesAbysses` : l'eau arrête les machines, et la caisse ne se remplit pas comme prévu. La comparaison dit alors où elle s'est arrêtée, statut 2.
- Une nuit à deux est comptée par le réglage du kit (assaillants en plus), pas jouée à deux.
- Codes, amis et tenues viennent des réglages : ils ne passent pas par `--compare`. Le don d'un code est joué par `play/Codes.play` du jeu.
- Les étages d'un tycoon n'ont pas encore de mot dans la fiche : rien n'est joué pour eux.
- Un parcours mis à plat et une course chronométrée ne se comparent pas : le joueur de la comparaison ne sait ni grimper ni conduire. Statut 2, avec la raison.
- Une partie est faite de gestes écrits d'avance : ses gains par minute sont vrais, son joueur ne l'est pas.

- Seule la première visite est comparée, dix minutes sans `--minutes`. Les jours suivants suivent les mêmes règles, mais ne sont pas rejoués.
- Les animaux sortis, les objets rares et le butin du vrai jeu sont donnés au calcul : les chances elles-mêmes ne sont pas comparées. Deux butins de même couleur se distinguent par l'argent gagné.
- Au-delà de 60 œufs, la comparaison s'arrête : la mémoire du simulateur n'y suffit pas.
- Le joueur marche, ou pilote, tout droit, et joue seul. Un engin tourne sur place, puis accélère ; la comparaison le pose à ces endroits, elle ne tient pas le volant.
- Roblox rend 1 % de vie par seconde. Le calcul le compte, le simulateur non : la comparaison joue sans.
- Objets et ennemis dans les mêmes zones : le calcul joue les deux, mais les ennemis n'y frappent pas qui récolte. La comparaison ne joue alors que la première moitié. Le rapport dit les deux.
- La moitié où le joueur n'est pas s'arrête, sauf les machines ; les ennemis le suivent quand il rentre à pied.
- La vitesse des mains, les chutes et le goût des joueurs sont supposés. Seuls de vrais joueurs les diront.

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `targets.blood` | tous les choix, avec leur raison |
| `field.blood` | la fiche, la carte et les règles en nombres |
| `life.blood` | un joueur, coup par coup : envies, achats, menus |
| `vein.blood` | simulateur riche : filon rare, outils chargés ou larges, butin, animaux qui récoltent |
| `tycoon.blood` `parkour.blood` `race.blood` | tycoon, obby, course |
| `fight.blood` `arena.blood` | ennemis, vagues, butin ; les murs et le sol de la carte |
| `route.blood` | comment les ennemis contournent les murs : `EnnemisChemins` du kit `ennemis`, recopié ligne à ligne ; un changement là-bas se reporte ici |
| `shoot.blood` | genre `tir` : visée, couverts, adversaires, parties |
| `sea.blood` | genre `naval` : navires, flottes, caisses, retours au port |
| `hands.blood` | genre `gestes` : outils, objets portés, ce qui repousse, prises au bon moment |
| `bag.blood` | sac, marchand, et le vent de `RucheDesVents` |
| `night.blood` | nuits : assauts, coeur à tenir, aube |
| `maps.blood` | les cartes avec angles, formes et arcs, mises en blocs simples |
| `once.blood` | codes, amis et tenues |
| `gun.blood` | les variantes : arme et engin |
| `quests.blood` `levels.blood` | quêtes, collection, heures à gain doublé ; améliorations, arbre |
| `halves.blood` | deux genres : où aller, et ce qui continue sans le joueur |
| `leap.blood` | la marge d'un saut, l'ordre des étapes, les tours entiers |
| `rebirth.blood` `robux.blood` | renaissances, mur ; produits et passes |
| `content.blood` `names.blood` | les lignes à ajouter, et leurs noms |
| `build.blood` | de la fiche et des kits aux nombres |
| `price.blood` | les prix trouvés en jouant, et leur écriture |
| `findings.blood` | ce qui ne va pas |
| `play.blood` | la même visite dans le vrai jeu |
| `actual.blood` | les réglages et les cartes du jeu, à la place de ceux de la fiche |
| `seen.blood` | les parties et le robot, avec un regard sur la bourse |
| `copies.blood`, `guard.blood` | la copie qu'on joue ; jamais muet, coupé seulement sur demande |
| `report.blood`, `main.blood` | le rapport et la commande |
