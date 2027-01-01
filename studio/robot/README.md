# Le robot : un faux joueur essaie tout le jeu

```
studio robot JEU                        le rapport, en français
studio robot JEU --json                 le même, pour `studio note`
studio robot JEU --preuves DOSSIER      pour chaque défaut : une partie, son histoire, une image
studio robot JEU --partie FICHIER       rejoue une de ces parties : le défaut est-il encore là ?
bash tests/studio_robot.sh [DOSSIER]    les épreuves ; rapports dans DOSSIER
```

Aucune partie à écrire. Code 0 : le robot a joué, même s'il a trouvé des défauts. Code 2 : ce dossier n'est pas un jeu qui marche, `{"ok":false,"error":"…"}`. `ok` est faux s'il reste un défaut grave.

## Ce qu'il fait

1. Il arrive, regarde la carte, et attend une minute : ce qui bouge ou se gagne tout seul n'est l'effet de rien.
2. Il marche vers chaque objet, le touche, le clique ou l'utilise, ouvre chaque menu, appuie sur chaque bouton, essaie les outils et vingt touches.
3. Il s'approche de chaque corps qui a une vie, essaie ses outils, un clic, puis des touches, et frappe avec ce qui blesse. S'il meurt, il revient, trois fois au plus.
4. Il finit les courses et les obbys : le départ, les étapes dans leur ordre, les tours, puis l'arrivée. Il saute de plateforme en plateforme et attend une dalle qui clignote.
5. Il gagne de quoi payer le prix suivant, attend cinq minutes, puis quitte et revient.
6. Il reçoit dix millions, plus si un prix l'exige, et essaie tout ce qui se vend, Robux compris (simulés), puis quitte et revient encore, rouvre les menus sur un téléphone de 667 x 375, et meurt une fois.
7. Un autre joueur arrive avec un client modifié, et cent pièces : clics à 4000 studs, quarante demandes au même instant, seize mauvaises valeurs à chaque place de chaque RemoteEvent et RemoteFunction. Si le serveur s'arrête, la partie est rejouée jusque-là et le robot passe au suivant.
8. Deux joueurs recommencent ensemble : l'un agit pendant que l'autre attend, ils prennent le même objet au même instant, se frappent, échangent, puis l'un part et un inconnu arrive.

Les deux dernières visites jouent en même temps, chacune dans sa partie. Une accusation doit arriver **deux fois** : ses actions sont rejouées dans une partie neuve, et ce qui n'y revient pas descend à « à regarder », avec la raison.

`secondes` compte le temps **du jeu** de la visite d'un seul joueur, pas celui de l'ordinateur : le même jeu donne les mêmes octets. Une attente est coupée en pas d'une seconde : le simulateur arrête un jeu qui calcule plus de trois secondes dans un pas. Repères sur quatre cœurs : 0,2 s pour CoinRush, 6 s avec tous les kits, 4 à 8 s pour une course ou un obby complet, 19 s pour une grande arène pleine d'ennemis.

## Un parcours, sans qu'on le lui dise

Une étape est un endroit qui écoute un contact, ou dont le nom dit ce qu'il est (`Checkpoint3`, `Etape_Lave`, `Porte_Boucle_2`, `Stages/4`…), même si le serveur regarde seulement où est le joueur. Les noms d'une même famille font un parcours, dans l'ordre de leurs numéros, sinon de leur distance à l'arrivée. Le robot reste sur le départ jusqu'à ce que le jeu réponde. Ce qui renvoie en arrière (lave, portail) est évité ensuite. Ce qu'un parcours ou un combat rapporte compte comme un gain : un jeu où l'on ne gagne que là n'est pas « bloqué ».

## La preuve d'un défaut

`--preuves DOSSIER` écrit, pour chaque défaut, dans l'ordre du rapport :

| Fichier | Contenu |
| --- | --- |
| `01-CODE.play` | la plus courte suite d'actions trouvée qui le refait |
| `01-CODE.trace.txt` | la même partie, seconde par seconde, et ce que chaque action a changé |
| `01-CODE.svg` | l'écran, ou la carte vue de haut, avec l'élément entouré ; en vert, où un joueur peut aller |

Le robot tient un journal dans les mots d'une partie. Il en retire des actions, puis raccourcit les attentes, tant que **le même signe** reste : même somme, même erreur, même objet. La ligne `#signe` du fichier le décrit. Enfin la partie est essayée par le vrai `studio play`, sur une copie du jeu. `refait_par` dit qui l'a refaite : `studio play`, `robot`, ou personne, avec la raison.

- Une partie **constate** ce que le robot a vu : elle passe tant que le jeu le fait, ou s'arrête sur la même erreur. Pour savoir si un défaut est corrigé, utiliser `--partie` : lui regarde aussi ce qu'une partie ne sait pas dire (rien n'a été reçu, aucun chemin n'existe).
- Cinq mots manquent à `studio play` : ils sont écrits après `#robot`, et seul le robot leur obéit.

| Ligne | Effet |
| --- | --- |
| `#robot go NOM X Y Z` | le personnage est mis là |
| `#robot send NOM REMOTE VALEUR…` | ce client appelle le serveur sans passer par l'écran |
| `#robot also ACTION` | au même instant que l'action d'avant |
| `#robot blade NOM OUTIL CORPS` | la lame tenue en main touche ce corps |
| `#robot screen NOM L H` | la fenêtre a cette taille |

`studio play` comprend aussi les trois premiers : le robot essaie d'abord ces lignes sans `#robot`, et garde cette forme quand elle montre le défaut.

## Ce qui compte comme accessible

Le robot marche à 16 studs par seconde, saute, tombe, prend une plateforme qui bouge, et passe une porte une fois ouverte. Il ne se téléporte jamais de lui-même. Un objet cliqué doit être à portée. Il ne voit pas les intentions, et ne lit les noms que pour l'ordre d'un parcours.

Un objet transparent n'est cherché qu'après le reste : un vrai joueur ne le voit pas.

## Deux résultats séparés

Chaque défaut dit qui l'a trouvé, dans `par`, et le JSON garde les deux verdicts :

- `joueur` : en agissant avec ce qu'un joueur voit et peut faire.
- `etat` : en lisant l'état du jeu, avec un cadeau du robot, avec un mensonge de client, ou à deux.

Un contact n'est envoyé au jeu qu'après un chemin trouvé jusqu'à l'objet. `partie-impossible` compare avec `play/` : une partie touche un objet directement et passe, même si personne ne peut y aller. Preuve : les jumeaux `minerai` et `minerai-loin`.

## Les défauts

| Code | Niveau | Sens |
| --- | --- | --- |
| `erreur-script` | grave | un script s'arrête pendant une partie honnête |
| `jeu-arrete` | grave | le serveur ne répond plus |
| `achat-vide` | grave | payé, et rien de reçu ; en monnaie, payé deux fois pour être sûr |
| `achat-gratuit` | grave | un prix que l'on obtient sans l'avoir |
| `achat-perdu` | grave | acheté, et perdu au retour |
| `barriere-fermee` | grave | un passage acheté, et son mur qui bloque encore |
| `cadeau-repete` | grave | ce qui s'annonce « du jour » est donné trois fois dans la même visite |
| `progres-perdu` | grave, à regarder | un score plus bas au retour ; grave s'il sert à payer ou si rien n'est gardé |
| `bloque` `ressource-absente` | grave | plus rien à gagner alors qu'il reste à acheter ; une monnaie que rien ne donne ; un prix à plus de 5000 heures ; ou rien à faire, même si un score monte seul ; la carte n'a jamais eu d'objet |
| `carte-vide` | grave, à regarder | aucun sol, ou seulement le bloc d'arrivée |
| `zone-jamais-atteinte` | grave, à regarder | un sol où l'on ne peut pas aller ; grave s'il porte un objet |
| `partie-impossible` | grave | une partie de `play/` utilise un objet que le joueur ne peut pas atteindre |
| `objet-jamais-atteint` | moyen | ni en marchant, ni en sautant, ni en tombant |
| `objectif-invisible` | moyen, à regarder | ce qui rapporte est transparent sans rien à sa place, ou enfermé ; moyen si tout l'est |
| `objectif-cache` | moyen | de l'arrivée et 24 studs autour, un mur cache tout ce qui rapporte, et aucune flèche ne le montre |
| `bouton-masque` `texte-masque` | moyen | toujours sous un autre élément |
| `bouton-hors-ecran` `texte-hors-ecran` | moyen | toujours hors de l'écran, ou du téléphone |
| `modele-jamais-pose` | moyen | un script crée une pièce et oublie `Parent` |
| `son-silencieux` | moyen | joué sans numéro, à un volume qui reste à 0, ou hors du jeu |
| `argent-negatif` `argent-faux` | grave | une somme sous zéro, ou qui n'est plus un nombre |
| `argent-triche` `prix-client` | grave | le client choisit la somme reçue, ou le prix payé |
| `nombre-fractionnaire` | grave | une moitié de ce qui se compte un par un |
| `clic-loin` `rafale` | grave | payé sans regarder la distance, ou la cadence ; aussi sur plusieurs objets à casser |
| `paie-un-autre` `vole-un-autre` | grave, moyen | ce que l'un fait paie ou ruine l'autre ; moyen s'il est payé lui aussi |
| `recompense-doublee` | grave | un objet qui disparaît une fois et paie deux joueurs qui le touchent, ou deux fois le même joueur qui le frappe ; deux joueurs payés pour l'avoir frappé ensemble, c'est permis |
| `frappe-loin` | grave | un coup qui blesse à 500 studs |
| `sauvegarde-partagee` | grave | un inconnu arrive avec le score d'un autre |
| `expulse` `sans-corps` `mort-sans-retour` | grave | le joueur honnête ne peut pas jouer |
| `contact-double` | moyen | un passage payé pour chaque partie du corps |
| `bouton-sans-effet` `objet-sans-effet` | moyen, à regarder | rien ne change, ou aucun script n'écoute |
| `valeur-cassee` | moyen | un script du serveur s'arrête quand un client ment |
| `attente-infinie` | moyen | `WaitForChild` sur ce qui n'arrive jamais |
| `argent-perdu` `rien-a-gagner` `simulateur` | à regarder | à juger par une personne |

Dans `vu`, `jamais` est la liste des objets que le robot n'a pas pu atteindre, et `trop_cher` ce qu'il n'a acheté qu'avec l'argent offert : pas un défaut, mais ce qu'un joueur n'aura pas dans sa première visite.

Un bouton de récompense (« +40 », « Prendre ») qui demande au serveur alors qu'un compte est affiché à 3 / 10 attend son heure : rien n'en est dit. Une action que le robot n'a pas pu faire est dite sous `simulateur`, et l'erreur d'un script du jeu reste une erreur, même quand elle arrête l'action.

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `probe.blood` | la sonde Luau : obéit, et dit ce que le jeu change |
| `live.blood` | la partie ouverte (`docs/PLAY.md`), et la même partie rejouée |
| `run.blood` | un tour de jeu, et ce qu'il a changé |
| `ground.blood` `walk.blood` `reach.blood` | la carte, les chemins, ce qui n'est jamais atteint |
| `see.blood` | l'écran et la carte, comme un joueur les voit |
| `play.blood` `promise.blood` | le joueur honnête, et ce que le jeu promet |
| `route.blood` `fight.blood` | les parcours, puis les combats |
| `cheat.blood` `pair.blood` | le tricheur, puis deux joueurs |
| `acts.blood` `again.blood` `prove.blood` `picture.blood` | le journal, la réduction, la preuve, l'image |
| `report.blood` | texte et JSON |

Un nouveau défaut à trouver : un petit jeu dans `tests/robot/jeux/NOM`, et sa ligne dans `tests/robot/attendus.txt`, puis la taille de l'épreuve dans `games_tests.blood`, qui mesure les défauts trouvés, manqués et les fausses alertes. Un jeu sans ligne est sain : le robot ne doit rien en dire. Dans `prove_tests.blood`, `CURES` corrige un jeu et vérifie que la preuve se tait.

## Limites

- Seulement ce que le simulateur sait jouer (`studio/sim/README.md`). Un jeu sans défaut ici reste à essayer dans Roblox Studio.
- La réduction retire tant qu'elle peut, en 160 essais (50 pour un très grand jeu, une minute environ) : la suite gardée est courte, pas toujours la plus courte possible.
- La vue ignore les coins, les maillages et les pièces à moitié transparentes : elle peut laisser passer un objet caché, pas en inventer un. Au-delà de 3000 pièces, elle ne dit rien.
- `objectif-cache` ne juge que les jeux où l'on gagne par des objets présents dès l'arrivée.
- `cadeau-repete` se fie aux mots lus (« jour », « daily », « demain »…), `barriere-fermee` à un nom commun entre le mur et l'achat.
- À deux, deux coéquipiers payés ensemble ne sont pas un défaut, et un tir entre coéquipiers n'est pas signalé. Un échange n'est mené au bout que s'il se fait par des boutons. Un coup donné par le contact d'une arme n'est essayé que contre les ennemis, pas entre joueurs.
- L'état d'un client qui remonte au serveur n'est pas cherché : le simulateur partage encore les objets entre les deux (`clients-isoles`).
- Un script qui garde l'ancien écran après une mort (`ResetOnSpawn`) rend les boutons muets : le robot ne le dit pas encore.
- Un ennemi n'est frappé que de près, face à lui : un arc ou un sort qui vise avec la souris n'est pas essayé. Une étape qui ne compte pas, au milieu d'un parcours, n'est pas dite. Un parcours sans numéro ni nom d'étape n'est pas reconnu.
- Une plateforme qui bouge n'est pas attendue pendant un saut, seulement une dalle qui disparaît sur place, et qui clignotait déjà à l'arrivée.
- Si le simulateur s'arrête sans donner de raison (mémoire, ou cinq minutes de calcul), le robot dit `jeu-arrete` sans savoir laquelle.
- Le chemin est généreux : saut de 12 studs, coins arrondis. Un terrain (`Terrain`) n'est pas lu : rien n'est alors dit des lieux. Un maillage, une charnière ou un moteur physique : le verdict devient « à regarder ».
- Un objet touché à distance n'est pas un défaut ici, car un simple `Touched` ne peut pas le savoir sans regarder la place du joueur. Le contrôler soi-même dans un jeu à classement.
- Une somme gardée hors de `leaderstats` n'est vue que dans un attribut ou une valeur du joueur, avec un nom de monnaie (`Cash`, `Coins`, `Or`…).
