# La fiche

Un texte d'environ 40 lignes décrit un jeu entier, d'un de ces six genres : `simulateur`, `combat`, `tycoon`, `obby`, `course`, [`tir`](#un-jeu-de-tir). Un exemple de chacun : `tests/game/*.fiche`. Une fiche peut aussi [mêler deux genres](#deux-genres-dans-un-jeu). Le studio le lit, signale toutes les erreurs d'un coup, puis fabrique la carte, les modèles et les réglages.

```
nom MineRush
genre simulateur
theme mine
langue francais
monnaie Or depart 50
monnaie Gemmes
zone Carrière
  objet Rocher gain 5 coups 3 nombre 10
  objet Cuivre gain 12 coups 5 nombre 6 couleur orange
zone Grotte prix 500
  objet Rubis gain 1 Gemmes coups 10 nombre 3 modele cristal couleur rouge
zone Volcan prix 20 Gemmes
  objet Diamant gain 200 coups 12 nombre 5
article Pioche en fer prix 150 force 2
oeuf Œuf de pierre prix 100
  pet Taupe chance 60 bonus 10
  pet Dragon chance 10 bonus 100
cadeau 25 50 100
```

## Écrire une ligne

Un mot, un nom, puis des réglages dans l'ordre voulu. Les espaces du début, les accents et les majuscules des mots ne comptent pas. Une ligne qui commence par `#` est ignorée.

| Mot | Combien | Réglages |
| --- | --- | --- |
| `nom` | 1, obligatoire | le nom du jeu |
| `genre` | 0 ou 1 | `simulateur` (sans cette ligne), `combat`, `tycoon`, `obby`, `course`, `tir` |
| `theme` | 0 ou 1 | `mine` (sans cette ligne), `foret`, `bonbon`, `espace` |
| `langue` | 0 ou 1 | `anglais` (sans cette ligne) ou `francais` : les textes des écrans |
| `monnaie` | 1 à 3 | `depart` : 0 à 1000000000, sinon 0. Un seul mot |
| `zone` | 1 à 8 | `prix`, sauf pour la première, qui est gratuite |
| `objet` | 1 à 6 par zone | `gain` obligatoire ; `coups` 1 à 1000, sinon 3 ; `nombre` 1 à 20 ; `retour` 1 à 3600 secondes, sinon 8 ; `modele` ; `couleur` ; `partage`, seul : ceux qui l'ont frappé se partagent le gain, chacun selon ses coups |
| `rare` | 0 ou 1 sous un objet | `chance` 1 à 100 % et `gain` obligatoires ; `coups` 1 à 1000, sinon 10 ; `gagnant` `partage` (sans ce mot), `un` (celui qui a le plus frappé) ou `tous` ; `parjour` : gains par joueur et par jour ; `premier`, seul : le premier de la carte est rare dès le départ ; `couleur` |
| `article` | 0 à 20 | `prix`, et au moins un effet : `force` 2 à 100, `vitesse` 17 à 100, `saut` 51 à 200 ; pour un simulateur aussi les façons de frapper ci-dessous |
| `oeuf` | 0 à 6 | `prix` |
| `pet` | 1 à 8 par œuf | `chance` 1 à 1000000, `bonus` 0 à 1000 %, `couleur` au choix ; pour un simulateur, `recolte` 1 à 1000 : il frappe seul avec cette force, `toutes` les 1 à 60 secondes, sinon 2, à `portee` 5 à 200 studs du joueur, sinon 24 |
| `cadeau` | 0 ou 1 | 1 à 14 nombres, un par jour |
| `avec` | 0 ou 1 | d'autres kits : `ameliorations attaques collection echange equipes evenements menu mouvements musique quetes rebirth` |

`zone` sert au simulateur et au combat, `objet` et `rare` au simulateur, `force` à ces deux genres, et tous à un jeu qui mêle deux genres. Un autre mot est refusé, avec le genre où il va.

### Les façons de frapper

Pour un `article` d'un simulateur. Le joueur garde la meilleure de chaque façon parmi tous ses outils.

| Mot | Effet |
| --- | --- |
| `autour` 5 à 60 | le coup compte aussi pour ce qui est à tant de studs autour de l'objet visé |
| `ligne` 5 à 100 | et pour ce qui est derrière, jusqu'à tant de studs |
| `charge` 2 à 1000 | après un repos, un coup compte pour tant de coups |
| `repos` 2 à 60 | les secondes sans frapper que `charge` demande, sinon 2 |
| `aimant` 8 à 200 | ramasse de si loin ce qui tombe : il faut au moins une ligne `butin` |

```
objet Rocher gain 5 coups 4 partage
  butin Pépite gain 3 chance 50
objet Cuivre gain 7 coups 9
  rare Filon d'or chance 2 gain 100 coups 12 gagnant un parjour 5 premier couleur dore
article Marteau prix 150 force 2 autour 9
article Masse prix 300 force 2 charge 8 repos 3 aimant 20
oeuf Œuf prix 100
  pet Taupe chance 60 bonus 10 recolte 2 toutes 1 portee 30
```

### Les mots de chaque genre

| Genre | Mot | Combien | Réglages |
| --- | --- | --- | --- |
| combat | `ennemi` | 1 à 6 par zone ; 20 debout par zone, 50 par jeu | `vie` et `gain` obligatoires ; `degats` 0 à 100, sinon 5 ; `nombre` 1 à 12, sinon 4 ; `vitesse` sinon 11 ; `retour` sinon 8 ; `taille` en %, 30 à 300 ; `couleur` |
| combat, simulateur | `butin` | 0 à 4 sous un ennemi, un boss ou un objet | `gain` ; `chance` 1 à 100 %, sinon 50 ; `couleur` |
| combat | `coffre` | 0 à 2 par zone | `gain` ; `nombre` 1 à 4 |
| combat | `arene` | 0 ou 1, au bout de la zone au-dessus | `ennemis` de la première vague, sinon 3 ; `plus` à chaque vague, sinon 1 ; `pause` sinon 6 secondes |
| combat | `boss` | 0 ou 1, sous l'arène | comme un ennemi, et `tous` : une vague sur 2 à 50, sinon 5 |
| tycoon | `parcelles` | 0 ou 1 | 1 à 6 terrains, sinon 4 ; un par joueur |
| tycoon | `machine` | 1 à 24 avec les bâtiments, dans l'ordre d'achat | `prix`, 0 permis ; `gain` toutes les `toutes` secondes, sinon 2 ; `couleur` |
| tycoon | `batiment` | | `prix` ; `bonus` en % de tous les gains, sinon 20 ; `couleur` |
| obby | `etape` | 1 à 20 | `gain` ; `epreuve` `sauts`, `lave`, `poutres`, `marches` ou `disparait`, sinon chacune à son tour ; `longueur` 3 à 12, sinon 5 |
| obby | `arrivee` | 0 ou 1 | `gain` |
| course | `circuit` | 1 à 6 | `prix`, sauf le premier ; `gain` du bronze, x2 pour l'argent, x3 pour l'or ; `tours` 1 à 10 ; `longueur` d'un tour, 250 à 1000 studs, sinon 300 ; `haies` sinon 4 ; `turbos` sinon 2 ; `couleur` |
| tir | `partie` | 1 à 3, une par sorte | `gain` du vainqueur, le tiers pour qui a fini ; `sorte` `solo` `equipes` `zone` ; `but` en points, sinon 15, 30, 90 ; `duree` 60 à 1800 s, sinon 300, 360, 360 |
| tir | `arme` | 0 à 5, une par sorte | `sorte` `precise` `rapide` `proche` `explosive` `rebond` ; `degats` d'un tir, 1 à 200 ; `chargeur` ; sans aucune ligne, les cinq armes du kit |
| tir | `adversaire` | 0 ou 1 | `gain` d'une élimination ; `nombre` de combattants en tout, joueurs compris, 2 à 12, sinon 4 ; `niveau` `facile` `normal` `difficile` |

- Un coup sans arme enlève 10 de vie, et le kit en accepte 4 par seconde. Le premier ennemi doit tomber avant un joueur sans arme : sinon la fiche est refusée.
- La première machine ne coûte pas plus que l'argent de départ.
- On court à pied : il n'y a pas de véhicule. Les temps des médailles viennent de la longueur, des tours et des turbos.

- Un `objet` va dans la `zone` au-dessus, un `pet` dans l'`oeuf` au-dessus.
- `prix`, `gain` et `cadeau` : un nombre entier de 1 à 1000000000. Le nom d'une monnaie peut suivre le prix ou le gain. Sans nom, c'est la première monnaie.
- 40 objets debout par zone et 200 par jeu au plus. Sans `nombre`, un objet en a 8, ou moins s'il manque de place.
- `chance` compare les animaux d'un œuf : 60 sort six fois plus souvent que 10.
- Un animal peut être dans deux œufs, avec le même bonus et la même couleur.
- Un prix doit être dans une monnaie que les joueurs peuvent gagner : `depart` ne suffit pas, car après deux achats il ne reste rien. Le `cadeau` donne la première monnaie. Pour une zone, il faut gagner la monnaie dans une zone d'avant.

## Un jeu de tir

`genre tir` sort le kit `tir` : tout le jeu est l'arène (`Auto: true`), on y est dès l'arrivée, et les parties se suivent. Exemples : `tests/game/DuelDesDocks.fiche` (chacun pour soi) et `NeonTeams.fiche` (deux équipes, puis une zone).

- **L'arène** est une grille de sept sortes de couverts, la même vue des deux bouts : murs, caisses, piliers, balcon à marches. 3 x 5 couverts, 5 x 5 à partir de sept combattants. Un autre `nom` donne une autre arène. `shoot_tests.blood` la parcourt à pied, dans les quatre thèmes : départs, zone et balcons atteints, et un chemin droit entre tous les repères des adversaires.
- **Ce qui paie** : une élimination, la fin d'une partie, et quelques pièces au sol. Le reste (quêtes, premiers pas) suit, dans `code/server/PremierPas.blood`.
- **Un article ne donne que `saut`.** Le serveur du kit tient la même vitesse pour tous, et les dégâts viennent des armes.
- **Refusés avec `avec`**, chacun avec sa raison : `arbre`, `attaques`, `cinematique`, `classement`, `equipes`, `mouvements`.
- **La souris est prise par la visée** : P la rend pour ouvrir la boutique et les autres écrans.
- `genre_names()` ne donne pas `tir` : `studio plan` et `studio ways` ne savent pas encore l'écrire. `genre_every()` les donne tous.

## Deux genres dans un jeu

`genre` dit la première moitié ; les lignes de l'autre s'ajoutent. Monnaies, boutique, menu, animaux, cadeau et sauvegardes sont les mêmes pour les deux.

| `genre` | Accepte aussi | Où | Exemple |
| --- | --- | --- | --- |
| `simulateur` | `ennemi` `coffre` `arene` `boss` | dans ses zones : objets à gauche du chemin, ennemis à droite | `RucheDesIles` |
| `tycoon` | `zone` et tout ce qui va dedans, objets ou ennemis | au bout de la rue | `FortPirate` |
| `obby` | `zone` et tout ce qui va dedans, objets ou ennemis | un jardin à droite du parcours | `SautDesFruits` |
| `course` | `parcelles` `machine` `batiment` | un garage devant les circuits ; on y apparaît | `GarageTurbo` |

```
genre simulateur
zone Île aux fleurs
  objet Tournesol gain 5 coups 3
  ennemi Ourson vie 30 gain 10
  arene La ruche ennemis 3 plus 1
```

- Pour que les deux moitiés se voient au départ, mettre un objet et un ennemi dans la première zone. Une zone peut n'avoir que l'un des deux, sauf la première d'un `simulateur`, qui a au moins un `objet`.
- L'arène fait venir les ennemis de sa zone : il en faut un.
- Un `butin` va sous la ligne juste au-dessus, objet ou ennemi.
- Une fiche `combat` reste un combat : pour récolter aussi, écrire `genre simulateur`.
- Les quêtes, les premiers pas et les parties des deux genres sont là. `Zones.play` essaie chaque zone, fermée puis ouverte.
- Un jeu d'un seul genre garde ses fichiers, octet pour octet.

**La nuit et les clients** attendent leurs kits. Leurs lignes sont choisies, et refusées jusque-là avec ce qui s'en approche :

| Ligne | En attendant |
| --- | --- |
| `nuit La ruche vie 200 jour 180 duree 90` | une `arene` sous une zone |
| `clients Voyageurs gain 10 attente 30 nombre 4` | des `machine` |

Pour en ouvrir une quand son kit est là : ôter sa ligne de `SOON` (`genres.blood`), ajouter le mot à `read_kinds`, à `read_settings` et à `words` ou `also` de ses genres, lire sa ligne dans `Reader.row`, puis remplir `settings` et `kits`.

## Noms

- 1 à 24 caractères, sans `"`, `$`, `<`, `>`, `\`, `` ` ``, `{` ni `}`.
- Le nom court sert dans le jeu : sans accents ni signes, une majuscule à chaque mot. `Pioche en fer` donne `PiocheEnFer`. Il commence par une lettre.
- Deux lignes du même mot n'ont jamais le même nom court, même si seules les majuscules changent. Deux objets ne peuvent pas changer seulement par un nombre à la fin : le jeu numérote déjà les siens, `Rocher1`, `Rocher2`…
- Dans un jeu de deux genres, aussi : Arene, Piece, Caisse, Parcelle, Place, Arrivee pour un objet ; Decor, Suite, Passage, Arrivee, Arene, Caisse, Terrain1 à Terrain6 pour une zone.
- Noms réservés. Zones : Carte, Terrain, Camera, Depart, Recolte, Zones. Objets : Terrain, Depart, Camera, Head, Torso, Handle. Œufs : Egg, Pet, Pet1, Pet2… Articles : Row.
- **Un jeu en ligne garde ses noms** (monnaies, zones, articles, animaux, machines) et l'ordre de ses monnaies. Les sauvegardes des joueurs les contiennent : un nom qui change cache ce qu'ils possédaient, et le remettre le rend. La première monnaie est sauvée par sa place : elle peut changer de nom, pas de place. `studio game` donne la liste dans `lost`, une seule fois, au moment du changement.
- Le nom du jeu est libre : `Mine Rush` donne le fichier `MineRush`, et le titre des images garde le texte écrit.
- Un nom peut contenir le mot d'un réglage : `article Potion de force prix 150 force 2`.

## Modèles et couleurs

Modèles : `rocher`, `cristal`, `arbre`, `champignon`, `buisson`, `sucette`, `gateau`, `caisse`, `tonneau`, `meteorite`.

Couleurs : `blanc`, `noir`, `gris`, `rouge`, `orange`, `jaune`, `vert`, `bleu`, `violet`, `rose`, `marron`, `beige`, `turquoise`, `cyan`, `dore`, `argent`, avec `clair` ou `fonce` si besoin, ou un code comme `#FF8800`.

Sans ces réglages, le studio choisit d'après le nom (Rubis est un cristal rouge) ou d'après le thème, et deux objets ne se ressemblent jamais.

## Erreurs

`read` donne 20 erreurs au plus, dans l'ordre des lignes. Chacune a le numéro de la ligne, ce qui était attendu, une phrase et une ligne juste.

- Recopier l'exemple à la place de la ligne. S'il manque une ligne (ligne 0, zone sans objet, œuf vide, objet sans zone), l'exemple est la ligne à ajouter.
- Un exemple qui commence par `#` veut dire : cette ligne est en trop.

## Refaire un jeu

`studio game DOSSIER` après un changement de `studio.fiche`. Tout est lu et décidé avant la première écriture. La réponse dit :

| Mot | Sens |
| --- | --- |
| `written`, `removed` | fichiers écrits, fichiers dont la fiche ne veut plus |
| `kept` | fichiers que tu as changés ou effacés : jamais touchés |
| `alone` | fichiers que tu as changés et dont la fiche ne veut plus : gardés, et `reason` dit quoi en faire |
| `lost`, `warning` | ce que les joueurs d'un jeu en ligne ne verraient plus |
| `reason` | si une partie échoue alors que des fichiers ont été gardés : lesquels, et comment prendre les nouveaux |

- Un passage interrompu se finit au passage suivant, même si la fiche a changé entre les deux : `studio.made` garde ce qui allait être écrit (lignes `next/`).
- `studio game AUTRE.fiche DOSSIER` refuse de couvrir une fiche changée dans le jeu, ou celle d'un autre jeu.
- Des fins de ligne Windows ne comptent pas comme un changement.

## La carte

`world` donne `maps/Carte.scene`, un fichier `maps/ZONE.place` par zone et les modèles.

- Les zones se suivent vers -Z, séparées par une barrière `Wall_ZONE` de 14 studs de haut sur toute la largeur. `Sol_ZONE` est le sol, `Arrive_ZONE` le point d'arrivée, `Depart` le début du jeu.
- Un chemin libre de 10 studs passe au milieu. Chaque objet a 4 studs libres autour de lui.
- 1800 blocs au plus : une fiche très remplie a des modèles plus simples et moins de décor.
- Même fiche, mêmes fichiers. Les places viennent du thème et des noms des zones, jamais du hasard.

Les autres genres ont leur carte : un combat garde les zones et ajoute l'arène ; un tycoon est une rue de terrains, un dossier par terrain ; un obby monte de plateforme en plateforme au-dessus d'une mer qui ramène au dernier point (trou de 6 studs et marche de 4 au plus : un test le prouve) ; une course a une boucle par circuit.

## Les parties

Chaque genre reçoit les siennes. Les montants sont comptés ici, pas lus dans le jeu. Une partie donne un coup par seconde : un ennemi trop fort pour Ana n'y est donc pas battu, et un butin au hasard n'y est pas compté. Le tycoon se joue aussi sans argent donné : la première machine paie la deuxième.

Pour un simulateur, quatre parties de plus quand la fiche a de quoi les jouer dans la première zone : `Partage` (deux joueurs, chacun sa part), `Charge` (un coup fort, puis un coup simple), `Butin` (ce qui tombe à coup sûr est ramassé), `Recolteur` (un animal casse un objet que son joueur n'a touché qu'une fois). Un montant que le hasard, un outil large ou un animal a pu changer n'est plus compté.

## Limites

- Aucune partie faite par le studio ne montre `autour`, `ligne` et `aimant` : il faudrait connaître les distances de la carte. `veins_tests.blood` les joue sur un jeu réel.
- Dans un jeu de deux genres, `studio balance` joue seulement la première moitié.
- Une carte de deux genres peut avoir deux fois plus de blocs : 1000 à 1300 pour les quatre exemples, 4850 pour la plus grande fiche essayée, décor des kits compris.
- `studio balance` compte la `force` d'un outil, pas encore les façons de frapper, les objets rares, le butin d'un objet ni les animaux qui récoltent.

- Le robot ne suit pas un ordre : il touche les portes et les points au hasard des distances. Il ne finit donc ni une course ni un obby, et il marche dans la lave. Les parties `Course` et `Parcours` le font.
- Le robot ne voit pas un ennemi dans sa partie honnête : le kit cache le bloc cliquable et dessine le corps chez le joueur. Il ne les frappe que dans sa seconde partie, avec de l'argent donné. Les parties `Ennemis` et `Arene` les battent sans rien donner d'autre que l'arme.
- Au-delà de 420 studs de long, le robot regarde la carte par cases plus grandes qu'un stud et croit des passages fermés : le bout d'un long troisième circuit est dit « à regarder ». Le même circuit, seul dans son jeu, est atteint en entier.
- Le saut et la course sont calculés avec les valeurs de Roblox, pas mesurés dans Roblox.
- Un tycoon a autant de places que de terrains : régler le nombre de joueurs du serveur sur `parcelles`. Un joueur de trop attend.

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `game.blood` | ce que contient une fiche lue |
| `spell.blood` | accents, noms courts, nombres, couleurs, mots proches |
| `read.blood` | lecture et erreurs |
| `guide.blood` | l'aide affichée par `studio game` |
| `shapes.blood` | les modèles, boîte par boîte |
| `themes.blood` | les couleurs et le décor des thèmes |
| `world.blood` | la carte du simulateur et du combat |
| `genres.blood` | les genres, leurs mots et leurs lignes |
| `combat.blood` `tycoon.blood` `obby.blood` `course.blood` | réglages, carte et parties d'un genre |
| `shoot.blood` `shoot_words.blood` `shoot_world.blood` | le genre `tir` : ses lignes, ses mots et ses armes, son arène |
| `mix.blood` | deux genres dans un jeu : la carte commune, les erreurs, les parties |
| `steps.blood` | les premiers pas du joueur, et ce que les kits se disent |
| `extras.blood` | quêtes, améliorations, renaissance… d'après la fiche |
| `games_tests.blood` | un jeu par genre, avec les vrais programmes |
| `again_tests.blood` | une fiche qui change, un passage coupé, un nom retiré : rien ne se perd |
| `veins_tests.blood` | les façons de frapper, les objets rares, le partage et les animaux qui récoltent |
