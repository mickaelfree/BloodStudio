# La fiche

Un texte d'environ 40 lignes décrit un jeu entier, d'un de ces huit genres : `simulateur`, `combat`, `tycoon`, `obby`, `course`, [`tir`](#un-jeu-de-tir), [`gestes`](#les-gestes), [`donjon`](#un-donjon-un-boss-des-étages-une-tour). Un exemple de chacun : `tests/game/*.fiche`. Une fiche peut aussi [mêler deux genres](#deux-genres-dans-un-jeu). Le studio le lit, signale toutes les erreurs d'un coup, puis fabrique la carte, les modèles et les réglages.

`studio game` donne les mots communs et la liste des genres (25 lignes). `studio game combat` donne les mots de ce genre et une fiche entière à recopier (36 à 52 lignes). `studio game aide MOT` dit tout sur un mot : sa place, ses genres, ses réglages et leurs limites. Un mot rare n'est que là.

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
| `genre` | 0 ou 1 | `simulateur` (sans cette ligne), `combat`, `tycoon`, `obby`, `course`, `tir`, `gestes`, `donjon` |
| `theme` | 0 ou 1 | `mine` (sans cette ligne), `foret`, `bonbon`, `espace` ; ou un style de `studio theme` : `pirate`, `grimoire`, `arene` |
| `carte` | 0 ou 1, simulateur et combat | une vraie carte de `studio world` au lieu des zones en ligne : `ville ile plaine vallee foret canyon banquise archipel volantes grotte`. Chaque zone va dans le lieu de son nom, fermé par un mur. Pas avec une arène. Voir [retouches](../retouches/README.md#une-seule-carte) |
| `langue` | 0 ou 1 | `anglais` (sans cette ligne) ou `francais` : les textes des écrans |
| `monnaie` | 1 à 3 | `depart` : 0 à 1000000000, sinon 0. Un seul mot |
| `zone` | 1 à 8 | `prix`, sauf pour la première, qui est gratuite |
| `objet` | 1 à 6 par zone | `gain` obligatoire ; `coups` 1 à 1000, sinon 3 ; `nombre` 1 à 20 ; `retour` 1 à 3600 secondes, sinon 8 ; `modele` ; `couleur` ; `partage`, seul : ceux qui l'ont frappé se partagent le gain, chacun selon ses coups |
| `rare` | 0 ou 1 sous un objet | `chance` 1 à 100 % et `gain` obligatoires ; `coups` 1 à 1000, sinon 10 ; `gagnant` `partage` (sans ce mot), `un` (celui qui a le plus frappé) ou `tous` ; `parjour` : gains par joueur et par jour ; `premier`, seul : le premier de la carte est rare dès le départ ; `couleur` |
| `article` | 0 à 20 | `prix`, et au moins un effet : `force` 2 à 100, `vitesse` 17 à 100, `saut` 51 à 200 ; pour un simulateur aussi les façons de frapper ci-dessous |
| `oeuf` | 0 à 6 | `prix` |
| `pet` | 1 à 8 par œuf | `chance` 1 à 1000000, `bonus` 0 à 1000 %, `couleur` au choix ; pour un simulateur, `recolte` 1 à 1000 : il frappe seul avec cette force, `toutes` les 1 à 60 secondes, sinon 2, à `portee` 5 à 200 studs du joueur, sinon 24 |
| `cadeau` | 0 ou 1 | 1 à 14 nombres, un par jour |
| `sac` | 0 à 6 | les places, juste après le mot, 1 à 100000 ; `prix`, sauf pour le premier ; chacun plus grand que celui d'avant |
| `marchand` | 0 ou 1 par zone | rien d'autre ; le premier est dans la première zone |
| `nuit` | 0 ou 1, au bout de la zone au-dessus | `vie` de la base 50 à 1000000, sinon 200 ; `jour` 30 à 3600 secondes, sinon 180 ; `duree` de la nuit 30 à 3600 secondes, sinon 90 |
| `lieu` | 0 à 6 | un lieu où l'on part en groupe, dans un serveur à part, par le kit `lieux` ; `gain` de qui reste jusqu'au bout ; `joueurs` 1 à 50, sinon 8 ; `mini` pour partir, sinon 1 ; `attente` des autres, sinon 20 secondes ; `duree` 30 à 3600, sinon 180 ; `groupe`, seul : entre amis seulement ; `numero` du lieu sur Roblox, sans lui le même lieu. Un sol vide attend loin à droite de la carte : ce qu'on y met à la main tient (`studio retouches`) |
| `avec` | 0 ou 1 | d'autres kits : `ameliorations arbre attaques cinematique classement codes collection echange equipes evenements heros menu mesures mouvements musique quetes rebirth` |

`zone` sert au simulateur et au combat, `objet` et `rare` au simulateur, `force` à ces deux genres, et tous à un jeu qui mêle deux genres. Un autre mot est refusé, avec le genre où il va.

### Le sac et la nuit

```
zone Carrière
  objet Rocher gain 5 coups 3
  marchand
  nuit Le camp vie 300 jour 180 duree 90
sac 20
sac 50 prix 150
```

- Avec un `sac`, un objet cassé ne paie plus : il prend une place, et se paie chez le marchand. `sac` sans `marchand` en met un dans la première zone ; `marchand` sans `sac` donne un sac de 20 places. Il faut au moins un `objet`. Les sacs gardent leur ordre une fois le jeu en ligne.
- `nuit` va dans tout jeu qui a des zones. Les ennemis de sa zone attaquent, sinon ceux du jeu, sinon des ombres ; avec une `arene`, ceux des vagues. Réparer, renforcer et la récompense suivent le premier gain du jeu.

### Ce que fait chaque mot de `avec`, d'après la fiche

| Mot | Dans le jeu |
| --- | --- |
| `arbre` | l'arbre de talents du genre : `recolte` dès qu'on récolte, `combat` dès qu'on se bat, sinon `course` ; prix à l'échelle du premier gain, noms dans la langue |
| `classement` | un panneau et un podium près du départ : la première monnaie, et le record du genre s'il y en a un : meilleure vague (arène), meilleur temps du premier circuit (course), arrivées (obby) |
| `cinematique` | la première visite en trois plans, et l'arrivée du boss |
| `codes` | un code, `BIENVENUE` ou `WELCOME`, et un merci quand un ami vient ; changer la liste dans `code/server/CodesListe.blood` |
| `mesures` | les étapes de ce jeu, pour `studio stats` : arrivée, premier gain, premier achat, première zone, fin du genre, retour |
| `heros` | douze tenues, prix à l'échelle ; les animaux et les ennemis deviennent des créatures |
| `rebirth` | recommencer plus fort. **Dans un tycoon, toutes les machines et tous les bâtiments partent aussi** : l'écran le dit avant les deux questions |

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
| course, [en véhicule](#des-circuits-en-véhicule) | `vehicule` | 0 à 8 | `prix`, sauf le premier ; `vitesse` `acceleration` `tenue` ; `modele` `kart` `buggy` `bolide` ; `couleur` |
| tir | `partie` | 1 à 3, une par sorte | `gain` du vainqueur, le tiers pour qui a fini (rien sous 3) ; `sorte` `solo` `equipes` `zone` ; `but` en points, sinon 15, 30, 90 ; `duree` 60 à 1800 s, sinon 300, 360, 360 |
| tir | `arme` | 0 à 5, une par sorte | `sorte` `precise` `rapide` `proche` `explosive` `rebond` ; `degats` d'un tir, 1 à 200 ; `chargeur` ; sans aucune ligne, les cinq armes du kit |
| tir | `adversaire` | 0 ou 1 | `gain` d'une élimination ; `nombre` de combattants en tout, joueurs compris, 2 à 12, sinon 4 ; `niveau` `facile` `normal` `difficile` |

- Un coup sans arme enlève 10 de vie, et le kit en accepte 4 par seconde. Le premier ennemi doit tomber avant un joueur sans arme : sinon la fiche est refusée.
- La première machine ne coûte pas plus que l'argent de départ.
- Sans véhicule, on court à pied, et `longueur` reste à 1000 au plus. Les temps des médailles viennent de la longueur, des tours et des turbos.

- Un `objet` va dans la `zone` au-dessus, un `pet` dans l'`oeuf` au-dessus.
- `prix`, `gain` et `cadeau` : un nombre entier de 1 à 1000000000. Le nom d'une monnaie peut suivre le prix ou le gain. Sans nom, c'est la première monnaie.
- 40 objets debout par zone et 200 par jeu au plus. Sans `nombre`, un objet en a 8, ou moins s'il manque de place.
- `chance` compare les animaux d'un œuf : 60 sort six fois plus souvent que 10.
- Un animal peut être dans deux œufs, avec le même bonus et la même couleur.
- Un prix doit être dans une monnaie que les joueurs peuvent gagner : `depart` ne suffit pas, car après deux achats il ne reste rien. Le `cadeau` donne la première monnaie. Pour une zone, il faut gagner la monnaie dans une zone d'avant.

## Des circuits en véhicule

Deux mots au bout d'une ligne, et tout le jeu se conduit : `circuit Grand tour gain 20 vehicule kart`. Sans eux, une `course` garde ses octets. Exemples : `tests/game/KartDesDunes.fiche`, `tests/game/CupcakeCup.fiche`.

```
genre course
circuit Boucle des dunes gain 30 vehicule kart longueur 1500 tours 2 pente 12 sauts 1 turbos 3
circuit Grand désert prix 10000 gain 160 longueur 4200 pente 24 sauts 3 turbos 6
vehicule Kart rouge couleur rouge
vehicule Flèche prix 10000 vitesse 74 acceleration 38 tenue 135 modele bolide
article Moteur turbo prix 300 vitesse 8
article Pneus tendres prix 3000 tenue 25 acceleration 6
```

| Ligne | Réglages |
| --- | --- |
| `circuit` | `vehicule` `kart` `buggy` ou `bolide` : il suffit sur une ligne ; `longueur` d'un tour 800 à 6000 studs, sinon 1600 ; `pente`, la hauteur de la colline, 0 à 40, sinon 12 ; `sauts` 0 à 4, sinon 1 ; `turbos` 0 à 8, sinon 3 ; `prix` `gain` `tours` `couleur` comme à pied. Pas de `haies` |
| `vehicule` | `vitesse` en studs par seconde, 30 à 140 ; `acceleration` 10 à 90 ; `tenue` en degrés par seconde, 60 à 240 ; sans eux, ceux du `modele`. Le premier est donné, les autres ont un `prix`. Sans cette ligne, un seul véhicule |
| `article` | ce qu'il ajoute à tous les véhicules : `vitesse` 1 à 60, `acceleration` 1 à 60, `tenue` 1 à 90 ; de deux articles, le meilleur compte |

- **La route se plie au véhicule.** Les virages sont calculés pour que le premier véhicule les prenne à fond avec la moitié de sa tenue ; 34 studs de large, des bords qui ramènent, des portes tout du long. Un circuit trop court pour ses sauts et ses turbos est refusé, avec la longueur qu'il faut.
- **Les médailles** sont le temps de la loi du kit `vehicule` sur la vraie longueur de la route. L'argent va au premier véhicule bien conduit ; l'or attend un achat, le moins cher qui suffit : un article ou un autre véhicule. Changer un prix, une vitesse ou une longueur les recalcule.
- Dans le jeu, le kit `garage` : un véhicule par joueur, freins serrés sur la grille, l'écran Garage, les pièces de la route, le retour à la dernière porte. Le serveur ne compte une porte qu'à qui la passe en conduisant.
- Parties données : `Course` et un `Circuit_ID` par circuit, tenus au clavier d'un bout à l'autre ; `Triche` (posé sur une porte, tour coupé, véhicule pris sans payer) ; `Garage` (acheter, quitter, retrouver) ; `Histoire`.
- `studio balance` compte les temps, les gains et les prix des véhicules ; `--write` les écrit. Le robot et la visite de `studio note` conduisent aussi.
- **Pas encore** : un garage de `machine` et `batiment` dans un jeu où l'on conduit (la fiche le refuse), un circuit à pied à côté d'un circuit en véhicule.
- **Pas prouvé** : tout est joué dans le simulateur, avec la loi du kit, jamais dans Roblox. Le test à faire une fois dans Roblox Studio est dans [kits/garage](../../kits/garage/README.md).

## Un donjon, un boss, des étages, une tour

Une ligne chacun. Sans elles, une fiche garde ses octets.

| Mot | Où | Réglages |
| --- | --- | --- |
| `donjon` | 1 par jeu, au bout de sa `zone` ; les ennemis de la zone sont dans les salles | `gain` de la fin, obligatoire ; `coffre` sinon le quart du gain ; `joueurs` par groupe, 1 à 4 ; `groupes` en même temps, 1 à 6, sinon 3 |
| `niveau` | 0 à 3 sous le donjon, sinon Facile, Normal, Difficile | `salles` 3 à 12 ; `vie` et `degats` en % ; `fois`, ce qui multiplie le gain ; `essais` |
| `boss` | sous le donjon ; ou sous une zone, 1 par zone, sans arène au-dessus ou avec `arene` ; sous une `arene`, c'est celui des vagues, comme avant | `vie` et `gain` obligatoires ; `arene` 16 à 36 studs, sinon 30 ; `corps` `roi` `crabe` `totem` ; `degats` sinon 15 ; `vitesse` ; `taille` en % ; `couleur` |
| `etage` | 0 à 3 dans un tycoon | `prix`. Ce qui est écrit après se pose dessus, et attend qu'il soit acheté |
| `forme` | 0 ou 1 dans un obby | `tour` : le parcours monte autour d'une tour ; `serpent`, sans cette ligne |
| `evenement` | 0 à 6 | `fois` 2 à 10, ou `gain` : trois objets à trouver près du départ ; `heure` 0 à 23 UTC, sinon toutes les trois heures ; `minute` ; `duree` en minutes, sinon 15 ; `jour` 1 (lundi) à 7 |
| `objets` | 0 à 2 par zone | un thème du catalogue (`desert ecole espace foret marche mine neige pirate village ville`) ; `nombre` 1 à 40, sinon 12 |

- `genre donjon` est un `combat` qui exige un `donjon` : une fois lue, la fiche dit `combat`, et `note`, `balance` et le robot la jouent ainsi. `studio balance` ne compte pas ce que le donjon paie.
- Un boss debout prévient chaque coup au sol (kit `boss`), est payé dans la première monnaie et ne laisse pas de butin. Il lui faut un `ennemi` quelque part dans le jeu.
- `objets` cherche des places libres : jamais sur le chemin, à 4,5 studs de tout, pas dans une arène. S'il n'y a plus de place, il en pose moins. Seules les petites choses du catalogue sont prises (11 studs, 35 blocs).
- **`mesures` n'est pas ajouté à une fiche qui ne le dit pas** : elle changerait. Les huit exemples de `studio game GENRE` l'ont, donc tout jeu neuf l'a ; ôter le mot l'enlève.
- Avec `carte`, `donjon`, `boss` debout et `objets` sont refusés : la carte ne sait pas les poser.
- Exemples : `CryptesDuRoi`, `BoisDuCrabe`, `TourSucree`, `TourDesVents` (notes 88, 89, 84, 86). `lieu` : `GrotteAuxAmis`. Avec `groupe`, sur un petit téléphone, la ligne « C'est parti » du kit `lieux` couvre la croix des fenêtres jusqu'au départ.

## Un jeu de tir

`genre tir` sort le kit `tir` : tout le jeu est l'arène (`Auto: true`), on y est dès l'arrivée, et les parties se suivent. Exemples : `tests/game/DuelDesDocks.fiche` (chacun pour soi) et `NeonTeams.fiche` (deux équipes, puis une zone).

- **L'arène** est une grille de sept sortes de couverts, la même vue des deux bouts : murs, caisses, piliers, balcon à marches. 3 x 5 couverts, 5 x 5 à partir de sept combattants. Un autre `nom` donne une autre arène. `shoot_tests.blood` la parcourt à pied, dans les quatre thèmes : départs, zone et balcons atteints, et un chemin droit entre tous les repères des adversaires.
- **Ce qui paie** : une élimination, la fin d'une partie, et quelques pièces au sol. Le reste (quêtes, premiers pas) suit, dans `code/server/PremierPas.blood`.
- **Les écrans** des kits `tir` et `menu` sont rangés pour un téléphone de 667 x 375 (`shoot_screen`) : deux fenêtres côte à côte, et le bouton du menu loin des armes. À enlever le jour où les kits le font eux-mêmes.
- **Le robot** finit une manche et touche ce qu'elle donne (`shoot_tests.blood` y cache une erreur, qu'il trouve). Il ne sait pas viser : il n'élimine personne. Compter une à cinq minutes, selon le nombre de combattants.
- **Un article ne donne que `saut`.** Le serveur du kit tient la même vitesse pour tous, et les dégâts viennent des armes.
- **Refusés avec `avec`**, chacun avec sa raison : `arbre`, `attaques`, `cinematique`, `classement`, `equipes`, `mouvements`.
- **La souris est prise par la visée** : P la rend pour ouvrir la boutique et les autres écrans.
- `genre_names()` ne donne pas `tir` : `studio plan` et `studio ways` ne savent pas encore l'écrire. `genre_every()` les donne tous.

## Les gestes

Éteindre, soigner, réparer, nourrir, livrer, pêcher : ce qu'on fait de ses mains, sous une `zone`, avec le kit `actions`. `genre gestes` en fait tout le jeu ; un `simulateur` et un `combat` les prennent aussi. Exemple : `tests/game/PompiersDuVillage.fiche`.

```
zone Rue des Lilas
  action Éteindre sur Feu tenir 2 outil Tuyau jet gain 5 nombre 4
  remplir Tuyau a Pompe places 6
  propage Feu 30 secondes 12 au plus
  porter Habitant vers Ambulance gain 30 temps 60 nombre 2
zone Le jardin prix 200
  action Arroser sur Graine outil Arrosoir devient Pousse
  change Pousse en Fleur géante 20 secondes
  action Cueillir sur Fleur géante gain 15 devient Graine
```

- Mêmes mots que dans `kits/actions/README.md`, avec des noms de plusieurs mots ; en plus, `nombre` (1 à 20) et `couleur` pour la chose. Les nombres sont entiers.
- Une chose est sur la carte une fois, même si plusieurs lignes en parlent. L'outil et le lieu sont posés dans la zone de la ligne qui les nomme la première. Ce qui vient plus tard (`devient`, `en`) n'est pas posé.
- La forme vient du nom (feu, personne, animal, fleur, colis, seau, pompe, véhicule, maison, étang…), sinon de ce qu'on en fait : `HAND_LOOKS` dans `hands.blood`.
- Un `outil` qui porte le nom d'un `article` s'achète au lieu de se ramasser.
- 12 lignes de gestes par zone. Parties données : `Gestes`, `Propagation`, et pour le genre `Histoire` et `Zones`, montants exacts. Elles ne jouent pas le bon moment de `moment`, qui est tiré au hasard, ni une `action` sur une chose qui se porte aussi.
- `studio balance` ne sait pas encore compter ce genre, et `studio note` ne donne donc pas ses 11 points : l'exemple a 79.
- Pas dans un `tycoon`, un `obby`, une `course` ni un `tir`.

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

**Les clients** : la ligne est choisie, et refusée tant que la fiche ne sait pas poser leurs comptoirs :

| Ligne | En attendant |
| --- | --- |
| `clients Voyageurs gain 10 attente 30 nombre 4` | des `machine`, ou `studio add JEU clients` et les blocs du kit à la main |

Pour en ouvrir une quand son kit est là : ôter sa ligne de `SOON` (`genres.blood`), ajouter le mot à `read_kinds`, à `read_settings` et à `words` ou `also` de ses genres, lire sa ligne dans `Reader.row`, puis remplir `settings` et `kits`.

## Ce qu'un jeu neuf prend

Rien n'est ajouté sans être écrit : une fiche garde ses kits. L'exemple de `studio game` est un jeu qui tient une soirée, et toute fiche neuve en part. Une épreuve le mesure avec `studio balance --contenu soiree`.

| L'exemple | Du nouveau pendant | Note | Place |
| --- | --- | --- | --- |
| avant, 2 zones | 2 min 56 | 86 | 672 Ko |
| 3 zones, sans `avec` | 54 min | 89 | 812 Ko |
| le même, `avec quetes ameliorations` | 2 h 22 | 88 | 992 Ko |

Un kit à la fois, sur cinq fiches de `tests/game` sans leur ligne `avec`. Aucun n'améliore tout :

| Kit | RoyaumeMine | SlimeArena | CandyFactory | SkyJump | TurboRun | Place en plus |
| --- | --- | --- | --- | --- | --- | --- |
| aucun | 86 | 84 | 80 | 83 | 82 | |
| `quetes` | 86 | 85 | 80 | 83 | 81 | 125 Ko |
| `ameliorations` | 87 | 84 | 79 | 83 | 82 | 105 Ko |
| `rebirth` | 86 | 83 | 74 | 82 | 82 | 135 Ko |
| `cinematique` | 80 | 78 | | | | 0 à 40 Ko |
| `classement` | 85 | | | | | 160 Ko |
| `codes` | 86 | | | | | 150 Ko |
| `arbre` | 77 | | | | | 165 Ko |

- `cinematique` perd ses points au début : le visiteur de la note attend la fin de la scène.
- `arbre` et `classement` perdent les leurs à cause de leurs écrans : textes de 18 points, onglet « Aujourd'hui » déjà choisi que le robot croit sans effet.
- Ces notes ne voient ni l'envie de revenir, ni l'arbre dans le calcul : elles disent ce qui coûte, pas ce qui plaît. Les cases vides n'ont pas été mesurées.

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
- `maps/Kits_Abords.scene` tient ce que les kits neufs posent autour du départ : panneaux, podiums, `Vue_1` et `Vue_2`. Une épreuve y va à pied, dans chaque genre et chaque thème. Le marchand et la base de la nuit sont dans leur zone.
- Même fiche, mêmes fichiers. Les places viennent du thème et des noms des zones, jamais du hasard.

Les autres genres ont leur carte : un combat garde les zones et ajoute l'arène ; un tycoon est une rue de terrains, un dossier par terrain ; un obby serpente et monte de plateforme en plateforme, sur 48 studs de large, au-dessus d'une mer qui ramène au dernier point (trou de 6 studs et marche de 4 au plus : un test le prouve) ; une course a une boucle par circuit.

## Les parties

Chaque genre reçoit les siennes. Les montants sont comptés ici, pas lus dans le jeu. Une partie donne un coup par seconde : un ennemi trop fort pour Ana n'y est donc pas battu, et un butin au hasard n'y est pas compté. Le tycoon se joue aussi sans argent donné : la première machine paie la deuxième.

Pour un simulateur, quatre parties de plus quand la fiche a de quoi les jouer dans la première zone : `Partage` (deux joueurs, chacun sa part), `Charge` (un coup fort, puis un coup simple), `Butin` (ce qui tombe à coup sûr est ramassé), `Recolteur` (un animal casse un objet que son joueur n'a touché qu'une fois). Un montant que le hasard, un outil large ou un animal a pu changer n'est plus compté.

## Limites

- Aucune partie faite par le studio ne montre `autour`, `ligne` et `aimant` : il faudrait connaître les distances de la carte. `veins_tests.blood` les joue sur un jeu réel.
- `studio balance` ne compte encore ni l'arbre, ni les allers-retours du sac, ni la nuit, ni les codes, ni les tenues.
- Le parcours d'un obby va toujours dans le même sens, de côté en côté : `studio balance` le lit ainsi. Une tour est mise à plat, de point de retour en point de retour : ses distances sont en partie supposées, et la réponse le dit.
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
| `catalog.blood` | les 118 modèles de `assets/originaux/modeles` qu'un objet prend par leur nom : `modele FeuDeCamp` ; `studio game` les met à la taille d'une chose à frapper. Un test compare la liste au dossier |
| `themes.blood` | les couleurs et le décor des thèmes |
| `world.blood` | la carte du simulateur et du combat |
| `genres.blood` | les genres, leurs mots et leurs lignes |
| `combat.blood` `tycoon.blood` `obby.blood` `course.blood` | réglages, carte et parties d'un genre |
| `shoot.blood` `shoot_words.blood` `shoot_world.blood` | le genre `tir` : ses lignes, ses mots et ses armes, son arène |
| `large.blood` | donjon, boss debout, événements, mesures : lignes, réglages, places et parties |
| `tower.blood` | `forme tour` : chaque étape est un côté du carré |
| `drive.blood` | les circuits en véhicule : la route, les temps, réglages, blocs et parties |
| `garnish.blood` | `objets` : les choses du catalogue, là où rien ne gêne |
| `trips.blood` | `lieu` : lignes, réglages, sol vide et partie à plusieurs serveurs |
| `mix.blood` | deux genres dans un jeu : la carte commune, les erreurs, les parties |
| `bag.blood` | sac, marchand et nuit : lignes, réglages, blocs et parties |
| `hands.blood` | les gestes : lignes, formes, réglages, premiers pas et parties |
| `tree.blood` | l'arbre de talents, à l'échelle du jeu |
| `fresh.blood` | classement, première visite, codes, tenues : réglages, blocs et parties |
| `steps.blood` | les premiers pas du joueur, et ce que les kits se disent |
| `extras.blood` | quêtes, améliorations, renaissance… d'après la fiche |
| `games_tests.blood` | un jeu par genre, avec les vrais programmes |
| `fresh_tests.blood` | les mots neufs : lus, refusés, et leurs blocs atteints à pied |
| `again_tests.blood` | une fiche qui change, un passage coupé, un nom retiré : rien ne se perd |
| `veins_tests.blood` | les façons de frapper, les objets rares, le partage et les animaux qui récoltent |
