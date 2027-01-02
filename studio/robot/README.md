# Le robot : un faux joueur essaie tout le jeu

```
studio robot JEU                        le rapport, en français
studio robot JEU --json                 le même, pour `studio note`
studio robot JEU --preuves DOSSIER      pour chaque défaut : une partie, son histoire, une image
studio robot JEU --journal              avant le rapport, chaque action du joueur honnête, avec sa seconde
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

9. Le curieux, qui connaît le jeu par la première visite, change **une seule chose à la fois**, avec un nouveau joueur à chaque essai : payer avec exactement le prix, avec un de moins, deux fois, jusqu'au sac plein ; mourir ; écrire un code deux fois ; repasser sur une vieille étape ; partir trois secondes.
10. Deux amis jouent tout le jeu : ce que l'un paie, l'autre le reçoit-il ? Le classement suit-il ? Un échange changé après l'accord ? Et quand l'un part au milieu d'une manche ?

11. Le même joueur va et vient : arriver, mourir une fois, partir. Après chaque départ, le robot compte les objets que les scripts ont faits et les fonctions encore branchées. Puis la sauvegarde tombe en panne : au retour du joueur, jusqu'après son départ, et au milieu de sa visite.
12. Si quelque chose grandissait pendant la première visite, un joueur reste là sans rien faire, de 12 à 30 minutes de jeu.

Les visites 7 à 12 jouent en même temps, chacune dans sa partie, dès que le premier joueur a essayé tout ce qui se vend ; il finit la sienne pendant ce temps. Une accusation doit arriver **deux fois** : ses actions sont rejouées dans une partie neuve, et ce qui n'y revient pas descend à « à regarder », avec la raison.

`secondes` compte le temps **du jeu** de la visite d'un seul joueur, pas celui de l'ordinateur : le même jeu donne les mêmes octets. Une attente est coupée en pas d'une seconde : le simulateur arrête un jeu qui calcule plus de trois secondes dans un pas. Combien cela dure : « Le temps », plus bas.

## Le temps

| Jeu | Avant le 1er janvier 2027 | Maintenant |
| --- | --- | --- |
| `games/CoinRush` | 0,4 s | 0,4 s |
| `games/HorlogeFolle` | 220 à 300 s | 15 à 18 s |
| `games/ForgeDesAbysses` | plus de 100 s | 26 à 30 s |
| `games/DernierPhare` | plus de 100 s | 32 à 38 s |
| `games/GlisseAurore` | jamais fini en 24 min | 57 à 69 s |
| les onze fiches | 6 à 48 s | 3 à 16 s |
| `games/RucheDesVents` | le robot s'arrêtait lui-même | 39 à 43 s |
| tous les kits | coupé à 300 s | 57 à 77 s |

Le même jeu, demandé une deuxième fois, répond en moins d'une demi-seconde : [réponses gardées](../garde/README.md). Un script, une carte ou une partie qui change, et tout est rejoué.

Le même travail varie de 15 à 30 % d'une heure à l'autre sur une machine partagée. Deux jeux dépassent encore parfois la minute.

Le temps part dans les scripts du jeu, rejoués à chaque image. Quatre règles, aucune ne regarde la montre : le même jeu donne les mêmes octets sur un ordinateur lent ou occupé.

- **Les boucles se reposent** (`EASIER` dans `probe.blood`). Une partie ouverte joue 60 tours par seconde sans fin, pour la fenêtre qui la montre. Ici personne ne regarde : 10 tours après dix secondes, comme `studio play`, 5 pour ce qui dessine, et 20 images par seconde.
- **Ce qui bouge tout seul est dit une fois.** Après douze pas où personne n'a rien demandé, un nuage ou une lampe n'est plus la réponse à rien.
- **Un grand jeu a moins de temps pour recommencer** (`share_of`), selon la taille de son programme. Il est vu partout, et refait moins. Une accusation qui demande de tout rejouer descend à « à regarder » avec les mots « vu une seule fois ». L'erreur d'un script reste une erreur.
- **Rien n'attend pour rien.** Chaque visite rejoue ses propres accusations dès qu'elle finit, et les promesses s'essaient en même temps. Sur une même machine : `DuelDesDocks` de 30 à 23 s, `ArenaQuest` de 21 à 14, `RoyaumeMine` de 14 à 10, avec les mêmes rapports sur 184 jeux. Le reste est du calcul : 50 secondes de processeur pour `DuelDesDocks`, dont 20 qui se suivent forcément (la visite honnête, puis le client qui ment).

Un jeu qui calcule plus de trois secondes **de processeur** dans un pas est arrêté, et doit s'arrêter une deuxième fois sur les mêmes actions avant d'être accusé. Si l'ordinateur ne répond plus pendant dix minutes, le rapport dit « l'ordinateur était trop occupé », sous `simulateur`, et jamais `jeu-arrete`.

### Un très grand jeu

`build/studio robot JEU --temps 120` rend sa réponse au plus tard après 120 secondes. Un jeu trop grand pour être vu en entier a 600 secondes si l'on ne dit rien.

- **Les défauts se disent dès qu'ils sont trouvés**, sur la sortie d'erreur : `robot : 3 s, grave · erreur-script · code/server/Module7.blood:10`. Sans attendre, donc sans la deuxième vérification.
- **Ce qui n'a pas été essayé est nommé à la fin** : parmi seize parties, de « les objets de la carte » à « refaire chaque accusation ». En JSON, `coupe` et `pas_essaye`, et `ok` est faux : un rapport coupé ne prouve rien du reste. Il n'est jamais gardé.
- **Ce qui n'a pas été mené au bout n'accuse pas** : un rubis frappé quatre fois sur dix n'est pas « rien ne donne de Gemmes ». Le défaut descend à « à regarder », avec les noms.
- **Mesuré** sur un jeu fait pour cela, 12 000 blocs et 519 scripts : réponse entière en 31 s, première erreur dite à 3 s ; avec 12 secondes, réponse en 12,9 s. Un vrai grand jeu reçu de Roblox reste à mesurer.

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

## Ce que le jeu promet

Le robot lit les textes de l'écran, des panneaux et des boutons de la carte (`words.blood`) : un prix, un gain, une durée, `3 / 10`, « une seule fois », « un seul à la fois ». Il n'accuse que si le jeu se contredit : ce qu'il écrit contre ce qui arrive, ou le même geste qui ne donne plus la même chose quand rien ne l'explique. Une remise, un hasard, une durée ou une règle écrite (« tout repart à zéro », « stock : 1 ») le font taire.

- **Une phrase n'est pas un objet.** Un jeu peut garder ses textes dans les attributs du joueur : les recevoir n'est pas être servi.
- **L'argent peut être ailleurs que dans le score.** Si le cadeau du robot disparaît au premier gain, il gagne la somme en jouant, comme un vrai joueur.
- **Un refus s'écoute.** « Approche-toi de l'étal » : il va près de l'étal et recommence. Un compte qui avance (`95 / 100`) : il insiste.

## Ce que le jeu dit de lui-même

`play/promesses.txt` (et `play/*.promesses`, pour un kit) contient une promesse par ligne ; la grammaire est dans `studio/sim/README.md`. Le robot ne peut pas deviner qu'une épée devait coûter 25 et non 100 quand l'écran dit aussi 100 : le jeu doit le dire. Une promesse cassée est `promesse-cassee`, grave, avec sa plus courte partie.

| Promesse | Ce que fait le robot |
| --- | --- |
| `always stat …`, `limit` | regardée à chaque instant par le simulateur, chez le joueur honnête et le tricheur ; une limite dépassée par un cadeau du robot ne compte pas |
| `price NOM N` | un nouveau joueur paie : exactement N partent ; avec N - 1, rien ; avec N juste, il l'a. Si de l'argent tombe tout seul, l'achat est refait à un autre instant, six fois au plus ; toujours caché, la promesse n'est « pas essayée ». Ce qu'un nouveau ne peut pas acheter tout de suite est jugé sur l'achat de la première visite |
| `gives NOM N` | la première récolte d'un nouveau joueur, en douze gestes au plus |
| `lasts NOM N` | de l'achat au retour d'une valeur ou d'un texte à ce qu'il était, à 2,5 s ou un dixième près |
| `kept` `lost`, avec ou sans `death` | obtenir, partir et revenir (ou mourir), comparer ; pour un article sans valeur visible, les mots de son bouton |
| `shared` `own` | deux joueurs, un seul agit |
| `pilot key P`, `pilot say /auto`, `pilot click Hud/Auto`, et des secondes | le robot lance le pilote d'essai du jeu, le laisse gagner (120 s sans autre nombre), l'arrête de la même façon, et continue lui-même. Ce que le pilote gagne prouve que l'on peut gagner : pas de `bloque` pour cela |

- **Un nom** est celui d'un score, d'un attribut, d'un objet, d'un article ou d'un bouton, sans tenir compte des majuscules, des espaces et des accents ; `Bouton_Mixeur1` vend `Mixeur`. `%20` est un espace.
- **Rien n'est passé sous silence** : le rapport, et `promesses` dans le JSON, donnent les tenues, les cassées et celles qui n'ont pas pu être essayées, avec la raison. `always sum` ne vaut que dans une partie : le robot gagne de l'argent.
- `lost X` fait taire `progres-perdu` et `achat-perdu` pour X ; `death lost X` fait taire `perdu-en-mourant`.
- `sans_promesse`, dans le JSON, donne les lignes à écrire pour ce qui se vend et se compte sans promesse. Elles disent ce que le jeu **fait** : les relire avant de les garder.

Mesuré sur trois jeux faits par une fiche : sur 27 nombres de leurs réglages doublés un par un (prix, gains, exemples en commentaire), le robot en voit 0 sans les promesses de la fiche et 9 avec ; les autres n'ont pas de promesse (gains d'étapes, d'ennemis, de coffres). Sur 56 fautes d'un mot dans les scripts des kits, que les parties manquent, il en voit 1 dans les deux cas : une promesse ne dit que ce qu'elle dit. Dans ces trois jeux et huit autres, aucune promesse juste n'est accusée. Pas mesuré : des jeux écrits par un autre auteur.

## Ce qui compte comme accessible

Le robot marche à 16 studs par seconde, saute, tombe, prend une plateforme qui bouge, et passe une porte une fois ouverte. Il ne se téléporte jamais de lui-même. Un objet cliqué doit être à portée. Il ne voit pas les intentions, et ne lit les noms que pour l'ordre d'un parcours.

Un objet transparent n'est cherché qu'après le reste : un vrai joueur ne le voit pas.

**Les formes sont lues comme elles sont** : bloc tourné, rampe, coin, cylindre debout, couché ou penché, boule, virage. Le dessus d'une pièce vient de `scene.top_of`, le même calcul que dans tout le studio.

**Une mer ne brouille plus la carte.** Un sol de plus de 420 studs (mer, désert, plaine) n'est lu que jusqu'à 40 studs autour de ce qu'il porte et des objets à prendre. Un objet qui apparaît plus loin fait relire la carte. Avant, `studio world` en `cour` et en `canyon` donnait des cases de 3,5 et 3,8 studs : ni les murs ni les passages n'y étaient vus.

**Une carte trop large le dit** : au-delà de 630 studs de côté, les cases dépassent un stud et demi, rien n'est alors sûr, et la réponse donne la taille et la limite : « la carte fait 965 studs de côté, et le robot n'est sûr de ses passages que jusqu'à 630 ».

`maps_tests.blood` compare le robot au corps du simulateur (`Humanoid:MoveTo`) sur vingt cartes : quatre de formes, les onze de `studio world`, cinq de `studio tuiles`. Quatre-vingts marches chacune : le corps suit-il le chemin du robot, et s'arrête-t-il toujours à un endroit que le robot connaît ? Zéro écart sur les cartes de formes ; cinq au plus sont permis sur les autres, où l'on en voit quatre au pire. Un saut n'est pas comparé : le simulateur ne saute pas.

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
| `objectif-fige` | moyen | un objectif reste à 0 / 3 alors que le joueur fait ce que sa ligne demande ; grave s'il recule sous zéro |
| `avertissement` | moyen | un script refuse un réglage et le dit avec `warn` : une boutique ou une liste reste vide ; « à regarder » si ses mots ne parlent pas d'un refus |
| `achat-vide` | grave | payé, et rien de reçu ; en monnaie, payé deux fois pour être sûr |
| `achat-gratuit` | grave | un prix que l'on obtient sans l'avoir |
| `achat-perdu` | grave | acheté, et perdu au retour |
| `barriere-fermee` | grave | un passage acheté, et son mur qui bloque encore |
| `cadeau-repete` | grave | ce qui s'annonce « du jour » est donné trois fois dans la même visite |
| `progres-perdu` | grave, à regarder | un score plus bas au retour ; grave s'il sert à payer ou si rien n'est gardé |
| `retour-double` | grave | ce que le joueur possède augmente parce qu'il est parti et revenu |
| `recu-repaye` | grave | Roblox renvoie le même reçu (même `PurchaseId`), et le joueur est servi une deuxième fois |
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
| `frappe-loin` | grave | un coup qui blesse à 500 studs, entre deux fois quatre secondes où personne ne frappe et où personne n'est blessé |
| `achat-loin` `caisse-loin` | grave | en mer : un navire acheté loin du port ; une caisse prise par le personnage, le navire étant ailleurs |
| `tir-trop-rapide` `navire-trop-rapide` | grave | en mer : plus d'obus que la recharge n'en permet ; une vitesse que le client choisit |
| `navire-immobile` `canon-muet` `caisse-inutile` | grave, moyen | en mer : W, S, A, D n'avancent pas ; aucun coup ne part ; passer sur une caisse ne donne rien |
| `sauvegarde-partagee` | grave | un inconnu arrive avec le score d'un autre |
| `expulse` `sans-corps` `mort-sans-retour` | grave | le joueur honnête ne peut pas jouer |
| `contact-double` | moyen | un passage payé pour chaque partie du corps |
| `prix-menteur` `gain-menteur` | grave | le prix ou le gain écrit n'est pas celui qui arrive, aussi au troisième achat |
| `prix-refuse` `achat-double` | grave | avoir exactement le prix ne suffit pas ; racheter ce qu'on a déjà prend l'argent pour rien |
| `promesse-cassee` | grave | une ligne de `play/promesses.txt` n'est pas tenue ; une règle `always` est écoutée dans toutes les visites |
| `promesse-vide` | grave | vitesse, gains doublés, durée, soin ou prime promis, et rien ne vient |
| `perdu-en-mourant` `gain-apres-mort` `bouton-mort` | grave, moyen | ce qu'une mort enlève sans le dire, ce qu'elle multiplie, les boutons qu'elle rend muets |
| `code-repete` `cadeau-repete` | grave | un code ou un cadeau « une seule fois », repris tout de suite ou au retour |
| `etape-reculee` `etape-oubliee` | grave | une vieille étape efface les suivantes ; une étape « gardée » renvoie au départ |
| `objet-fantome` `vente-sans-fin` `arrivee-repayee` `toujours-le-meme` | grave | payé sans rien refaire : un objet déjà pris, une vente de rien, une arrivée sans course, le même endroit quand il en faut trois |
| `stock-negatif` `limite-depassee` `record-perdu` | grave, moyen | une recette prend ce qu'on n'a pas ; le sac déborde ; un record remplacé par un plus mauvais |
| `elimine-qui-joue` `plus-d-un` | grave | éliminé, et l'on gagne encore ; « un seul par joueur », et l'on en prend trois |
| `mauvais-objet` | grave | le bouton de la poule donne le mouton |
| `ecran-d-un-autre` `etat-pas-recu` | grave | un écran montre l'argent d'un autre ; qui arrive en cours de route ne voit pas où l'on en est |
| `bonus-cumule` `absence-fausse` `attente-sans-fin` | grave | « un seul à la fois » qui s'ajoute ; une absence payée trop ; « reviens dans 20 s » pour toujours |
| `sauvegarde-ecrasee` `place-jamais-rendue` | grave | partir pendant le chargement, ou revenir pendant une panne, courte ou longue, efface tout ; ceux qui sont partis gardent leur place |
| `recompense-volee` `objet-vole` | grave | seul l'écran vérifie : un client menteur a la prime à 0 / 5, ou l'objet jamais payé |
| `donne-a-un-autre` `un-seul-servi` `cadeau-perdu` | grave | l'un paie et l'autre est servi ; le deuxième n'a plus droit à rien ; un envoi perdu quand l'ami part |
| `classement-faux` `compte-fantome` | grave | 9 devant 12 ; un joueur parti compté encore debout |
| `echange-trompeur` `abri-perce` | grave | l'offre change après l'accord ; on est blessé là où c'est promis impossible |
| `accumulation` | grave, moyen | des objets, ou des fonctions branchées, qui s'ajoutent sans fin, avec le temps ou à chaque visite ; grave à partir de 60 par minute |
| `affichage-faux` `texte-casse` `compteur-negatif` | moyen | l'écran ne suit plus le nombre, montre `nil`, ou descend sous zéro |
| `bouton-sans-effet` `objet-sans-effet` | moyen, à regarder | rien ne change, ou aucun script n'écoute ; à regarder si un bouton de la même rangée répond et que celui-ci n'a pas pu être essayé après lui (un onglet déjà choisi) |
| `valeur-cassee` | moyen | un script du serveur s'arrête quand un client ment ; une erreur que le jeu fait déjà sans mensonge, au même endroit, n'est dite qu'une fois, comme `erreur-script` |
| `attente-infinie` | moyen | `WaitForChild` sur ce qui n'arrive jamais |
| `argent-perdu` `rien-a-gagner` `simulateur` | à regarder | à juger par une personne |

Dans `vu`, `jamais` est la liste des objets que le robot n'a pas pu atteindre, et `trop_cher` ce qu'il n'a acheté qu'avec l'argent offert : pas un défaut, mais ce qu'un joueur n'aura pas dans sa première visite.

Un bouton de récompense (« +40 », « Prendre ») qui demande au serveur alors qu'un compte est affiché à 3 / 10 attend son heure : rien n'en est dit. Une action que le robot n'a pas pu faire est dite sous `simulateur`, et l'erreur d'un script du jeu reste une erreur, même quand elle arrête l'action.

## Le parcours honnête

Une visite à part (`home.blood`) fait ce que fait un joueur : gagner, vendre, acheter, partir, revenir. Sont comparés : l'argent, les outils (et combien de chaque), les niveaux et autres valeurs du joueur, et ce que l'écran seul montre (« Animaux : 4 », la ligne « Chouette +30% » d'un panneau).

- **Trois retours sans rien gagner**, cinq secondes d'absence chacun. Trois, car un jeu peut payer deux fois et ne le montrer qu'au retour suivant.
- **Deux retours après un don** : ce gain doit y être une seule fois.
- **Deux retours immédiats**, 0,2 seconde après le départ : la partie d'avant se ferme peut-être encore. Ce qui manque alors, et manque toujours plus tard, est `progres-perdu`.
- **Ce qui est gagné sans l'aide du robot**, puis perdu deux fois de suite : `progres-perdu`. Ce qui est acheté, et n'est plus là après un et deux retours : `achat-perdu`.
- **Un sac** est rempli, puis vendu à ce qui se dit marchand. Trois sacs pleins que personne n'achète, et rien d'autre à gagner sur la carte : `bloque`. Ce que ces ventes paient sort de `trop_cher`.
- **Ce qui s'explique n'est pas dit.** Une absence d'une minute doit payer au moins trois fois celle de cinq secondes, et la suivante, courte, redevenir petite : c'est un gain hors ligne. Un cadeau du jour ne vient qu'une fois. Ce qui monte tout seul pendant la visite, ou parce qu'on réapparaît au départ, est retiré. Les visites, les jours, les temps et les numéros ne sont pas comptés.
- **Pas vu** : ce que ni le joueur ni l'écran ne montrent ; un gain en trop qui n'arrive qu'une fois ; une sauvegarde lente de Roblox (le retour immédiat est joué avec une sauvegarde rapide, sinon presque tous les petits jeux seraient accusés) ; un cadeau du jour faux quand le jour change vraiment, car l'horloge n'est pas avancée d'un jour ; un marchand dont ni le nom ni le panneau ne dit qu'il achète.

Un prix est aussi une faute de frappe possible : plus de cent mille fois le plus cher des autres, et plus de 500 000 heures au meilleur gain vu, c'est `bloque`, même si les améliorations multiplient les gains.

## En mer

Un jeu qui a le kit `naval` reçoit une visite de plus, en même temps que les autres (`sea.blood`).

- **Le capitaine tient la barre** : W, puis avec D et A, puis S. Il passe sur trois caisses, et tire dans quatre directions, loin du port. Le robot pose son navire au large pour cela : la route entière n'est pas faite.
- **Puis son client ment** : cinquante ordres de tir en une seconde et demie, des gaz d'un million, un achat en pleine mer, et son personnage posé sur une caisse à plus de 90 studs du navire.
- **Tout est vu deux fois** dans la visite avant d'être dit, avec ce qu'un tir honnête donne comme mesure. Ces défauts n'ont pas de partie rejouable : la mer a des vagues, des ennemis et du hasard.
- **Éprouvé** sur `FlotteDesIles` : aucune alerte sur le jeu sain, et les sept fautes plantées (recharge, chantier, gaz, caisse, barre, prime, canons) sont dites.
- **Pas vu** : les torpilles et les capacités tirées trop vite, un coup donné depuis le port, ce qu'un deuxième joueur vole au premier.

## Ce qui s'accumule, et la panne

Un jeu en ligne reste ouvert des jours, et sa sauvegarde tombe en panne. Les deux idées viennent de Godot, qui compte les objets vivants et orphelins (`doc/classes/Performance.xml`, MIT), et du collecteur d'OpenTelemetry, qui réessaie au lieu de perdre (Apache-2.0).

- **Une croissance, pas un grand nombre.** Il faut qu'un genre d'objet (même script, même ligne, même classe, même nom sans son numéro) augmente à chaque compte, aussi vite à la fin qu'au début. Une carte qui se remplit puis s'arrête, des feuilles qui s'en vont, des manches qui refont la carte, une réserve de balles, le livre des trente derniers visiteurs : rien n'est dit.
- **Chaque genre a son temps** : 12 minutes et 300 objets de plus, ou 30 minutes. Ce qui vient avec l'horloge n'est pas mis sur le compte des visites.
- **La panne finit toujours avant le jugement.** Le score d'avant doit revenir une fois la sauvegarde rétablie, avec une minute pour le lire.
- **Pas vu** : ce qui ne grandit que si l'on agit (une balle par tir) ; une table de script qui garde les joueurs partis ; un objet jamais posé, gardé dans une table (`modele-jamais-pose` dit l'oubli, pas le nombre) ; un plafond qu'on n'atteint pas en 30 minutes ou en 40 visites est pris pour une fuite.
- **Pas dit, exprès** : un jeu qui n'écrit qu'une fois, au départ, perd la visite si cette écriture rate. C'est le cas de presque tous les petits jeux sains de `tests/robot/jeux` ; rien de ce qui était gardé n'est perdu. Le kit `sauvegarde`, lui, réessaie.

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `probe.blood` | la sonde Luau : obéit, et dit ce que le jeu change |
| `live.blood` | la partie ouverte (`docs/PLAY.md`), et la même partie rejouée |
| `run.blood` | un tour de jeu, et ce qu'il a changé |
| `ground.blood` `walk.blood` `reach.blood` | la carte, les chemins, ce qui n'est jamais atteint ; `maps_tests.blood` les compare à une vraie marche |
| `see.blood` | l'écran et la carte, comme un joueur les voit |
| `play.blood` `promise.blood` | le joueur honnête, et ce que le jeu promet |
| `route.blood` `fight.blood` | les parcours, puis les combats |
| `cheat.blood` `pair.blood` | le tricheur, puis deux joueurs |
| `acts.blood` `again.blood` `prove.blood` `picture.blood` | le journal, la réduction, la preuve, l'image |
| `words.blood` `listen.blood` `hud.blood` | lire un texte, comprendre une réponse, comparer l'écran au jeu |
| `curious.blood` `keep.blood` `order.blood` | le curieux : une seule chose change ; la parole tenue ; l'ordre des gestes |
| `home.blood` | le parcours honnête : vendre, partir, revenir ; rien de perdu, rien en double |
| `sea.blood` | le kit naval : le capitaine aux touches, puis le même avec un client modifié |
| `budget.blood` | un temps tenu, les défauts dits tout de suite, ce qui n'a pas été essayé |
| `friends.blood` | les deux amis |
| `goals.blood` | les objectifs qui n'avancent pas, et ce que les scripts disent dans la console |
| `outside.blood` | ce qui s'accumule, et les pannes de sauvegarde |
| `report.blood` | texte et JSON |

Un nouveau défaut à trouver : un petit jeu dans `tests/robot/jeux/NOM`, et sa ligne dans `tests/robot/attendus.txt`, puis la taille de l'épreuve dans `games_tests.blood`, qui mesure les défauts trouvés, manqués et les fausses alertes. Un jeu sans ligne est sain : le robot ne doit rien en dire. Une promesse : une faute d'une ligne dans `tests/robot/promesses/fautes.txt`, sur un des jeux sains de `promesses/jeux` ; `promises_tests.blood` demande que la faute soit trouvée et que le jeu sain reste silencieux. Dans `prove_tests.blood`, `CURES` corrige un jeu et vérifie que la preuve se tait.

## Ce qu'il vaut sur un jeu qu'il n'a jamais vu

Cinq lots de 26 jeux écrits par quelqu'un d'autre : 10 défauts, leurs 10 jumeaux sains, 6 jeux sains qui ont l'air bizarres. Chaque lot est mesuré **une fois, avant d'apprendre dessus**. « Trouvé » : pour la bonne raison. « Accusé » : un jeu sain avec une alerte grave ou moyenne.

| Lot neuf | Robot d'avant | Robot au moment de la mesure |
| --- | --- | --- |
| 1 | 0 trouvé sur 10, 10 accusés sur 16 | pas mesuré |
| 2 | 0, 6 accusés | 0, 6 accusés |
| 3 | 3, 9 accusés | 4, 1 accusé |
| 4 | 4, 10 accusés | 4, 4 accusés |
| 5 | 1, 6 accusés | 1, 4 accusés |

Une fois appris, le même lot donne 5 à 10 défauts et aucun jeu sain accusé : ce n'est **pas** une mesure. Le robot accuse donc moitié moins à tort, mais ne trouve presque pas mieux ce qu'il n'a jamais vu : chaque jeu se trompe à sa façon, et chaque règle neuve attrape surtout le cas qui l'a fait écrire.

Hors de portée d'un robot sans yeux, avec l'exemple rencontré :

- **Ce qui demande de comprendre une phrase.** « Tout vendre sauf les pierres gardées » vend les pierres gardées ; le poissonnier « achète aussi celui qu'on tient à la main », et le refuse.
- **Un but presque atteint.** Sept chouettes sur huit, car deux portent le même nom : rien ne dit s'il en manque une ou si le robot l'a ratée.
- **Une règle propre à un genre.** Le drapeau qui devait rentrer à la mort du porteur.
- **Le goût.** Trop long, trop laid, injuste.

## Limites

- Seulement ce que le simulateur sait jouer (`studio/sim/README.md`). Un jeu sans défaut ici reste à essayer dans Roblox Studio.
- La réduction retire tant qu'elle peut, en 160 essais (50 pour un très grand jeu, une minute environ) : la suite gardée est courte, pas toujours la plus courte possible.
- Près d'un ennemi qui blesse sans arrêt, un coup venu de trop loin n'est pas jugé. Là où l'argent tombe tout seul pendant la marche, « avec N - 1, rien » n'est pas essayé, et la promesse est dite tenue si N partent.
- La vue ignore les coins, les maillages et les pièces à moitié transparentes : elle peut laisser passer un objet caché, pas en inventer un. Au-delà de 3000 pièces, elle ne dit rien.
- `objectif-cache` ne juge que les jeux où l'on gagne par des objets présents dès l'arrivée.
- `cadeau-repete` se fie aux mots lus (« jour », « daily », « demain »…), `barriere-fermee` à un nom commun entre le mur et l'achat ; si une porte de ce nom s'est ouverte, un autre mur du même nom n'est accusé que s'il garde quelque chose à lui seul : une haie de bord se tait.
- Ce qui est derrière une porte fermée qu'un script sait ouvrir (code, ordre, moment) est « à regarder », avec le nom de la porte : le robot ne devine pas un code. Un bouton muet après une mort a trente secondes pour répondre avant d'être accusé.
- `retour-double` ne compte pas un texte qui dit la vie du corps : qui revient est entier. La copie jamais posée d'une pièce qui est sur la carte n'est qu'« à regarder ».
- À deux, deux coéquipiers payés ensemble ne sont pas un défaut, et un tir entre coéquipiers n'est pas signalé. Un échange n'est mené au bout que s'il se fait par des boutons. Un coup donné par le contact d'une arme n'est essayé que contre les ennemis, pas entre joueurs.
- L'état d'un client qui remonte au serveur n'est pas cherché : le simulateur partage encore les objets entre les deux (`clients-isoles`).
- Un ennemi n'est frappé que de près, face à lui : un arc ou un sort qui vise avec la souris n'est pas essayé. Une étape qui ne compte pas, au milieu d'un parcours, n'est pas dite. Un parcours sans numéro ni nom d'étape n'est pas reconnu.
- Une plateforme qui bouge n'est pas attendue pendant un saut, seulement une dalle qui disparaît sur place, et qui clignotait déjà à l'arrivée.
- Si le simulateur s'arrête sans donner de raison (la mémoire), le robot dit `jeu-arrete` sans savoir laquelle.
- Les scripts d'un grand jeu tournent à 5 ou 10 tours par seconde : ce qui n'arrive qu'à 60 n'est pas vu. Au-delà de 2,2 mégaoctets de programme, un seul tour avec la fortune, et au plus trois demandes par RemoteEvent chez le tricheur.
- Le chemin est généreux : saut de 12 studs, coins arrondis. Entre deux murs, il passe si le trou fait deux studs ou plus, où que soit le trou et même en biais. De un à deux studs, il dit que le passage est trop étroit de face : un joueur peut s'y glisser de côté. Un terrain (`Terrain`) n'est pas lu : rien n'est alors dit des lieux. Un maillage, une charnière ou un moteur physique : le verdict devient « à regarder ».
- Un objet touché à distance n'est pas un défaut ici, car un simple `Touched` ne peut pas le savoir sans regarder la place du joueur. Le contrôler soi-même dans un jeu à classement.
- Une somme gardée hors de `leaderstats` n'est vue que dans un attribut ou une valeur du joueur, avec un nom de monnaie (`Cash`, `Coins`, `Or`…).
