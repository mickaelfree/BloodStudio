# Morceaux de jeu prêts

```
studio add MonJeu            la liste
studio add MonJeu boutique   ajoute boutique, et ce qu'il lui faut
```

| Kit | Ce qu'il fait |
| --- | --- |
| `sauvegarde` | garde les données de chaque joueur ; contrôle les demandes des clients |
| `monnaie` | gagner, dépenser, afficher, classer ; `Nombres` écrit 74.6 B dans la langue du joueur ; `Annonces` montre les messages de tous les kits, un à la fois |
| `direct` | un jeu en ligne : annoncer à tous les serveurs, prévenir et sauver avant une nouvelle version, écarter un tricheur avec une raison et une durée ; seulement les responsables écrits dans `code/server/DirectResponsables.blood` |
| `console` | essayer vite, sans jouer jusque-là : `argent 5000`, `aller Volcan`, `boss Roi`, `vague 10`, `zone toutes` ; F2, les deux sticks ou trois doigts tenus ; un panneau change les réglages des kits pendant le jeu et les écrit pour `studio change` ; seulement pour les responsables de `code/server/ConsoleResponsables.blood` et dans Roblox Studio, les autres ne reçoivent rien ; `Console.add` ou un module `NOMOrdres` en ajoute ; dans une partie : `console Ana vague 10` |
| `enligne` | changer un prix ou un nombre en ligne sans republier, et comparer deux valeurs entre deux moitiés des joueurs : une liste courte dans `EnligneSettings`, des bornes, et la valeur du fichier quand Roblox se tait ou dit n'importe quoi ; une hausse se lit dix secondes avant de se payer ; `studio enligne MonJeu` les montre et les change |
| `boutique` | objets contre monnaie, avec effets |
| `pets` | œufs, animaux qui suivent, gains en plus, et récoltent seuls avec `recolte` ; créatures qui marchent, volent, mangent et dorment, œufs par élément, trois pareilles en font une grande ; d'autres par `studio perso creatures` |
| `palette` | les huit couleurs du jeu au même endroit pour ses scripts, et des mots toujours lisibles dessus ; `studio theme MonJeu PALETTE` les écrit, avec tous les écrans des kits |
| `quotidien` | un cadeau par jour |
| `codes` | des codes cadeau que le serveur seul connaît, avec dates et nombre d'usages ; plus de gains quand un ami est là, l'invitation officielle, et un merci aux deux ; la liste est dans `code/server/CodesListe.blood` |
| `zones` | des zones à ouvrir dans l'ordre, avec barrière, prix, bouton pour y aller, et la caméra qui montre la nouvelle |
| `produits` | achats en Robux et passes |
| `recolte` | objets à frapper : ils cassent, rapportent et reviennent ; outils qui frappent autour, en ligne ou chargés, gain partagé, filon rare |
| `actions` | les gestes du jeu en une ligne : tenir un bouton pour éteindre, réparer ou fouiller ; porter et livrer ; remplir et vider ; nourrir et soigner ; pêcher ; ce qui se propage ou pousse ; dans une fiche, sous une `zone` |
| `creuser` | une mine qu'on creuse bloc par bloc : un bloc `Mine` de la carte donne le terrain, les minerais changent avec la profondeur, lampe et noir au fond, un bouton remonte, la mine redevient neuve après l'avoir annoncé ; paie avec `monnaie` ou remplit `sac` s'ils sont là |
| `sac` | un sac à places : la récolte le remplit (`Harvest: true`), on vend au bloc `Marchand`, on achète plus grand ; l'écran montre tout ce qu'on possède et permet de porter, trier, chercher |
| `ennemis` | des ennemis de blocs qui attendent, poursuivent, trouvent leur chemin (murs, portes, étages, rampes), frappent et rapportent ; avec `mouvements`, poings, pieds et épée blessent et font reculer ; garde et esquive ; un bloc `Ennemi_GENRE` de la carte est la place de l'un d'eux |
| `armes` | des armes à ramasser, choisir, comparer et équiper, avec leur traînée ; un bloc `Arme_ID` de la carte en donne une ; avec `ennemis`, `attaques`, `mouvements`, `butin`, `boutique`, `zones`, `sac` s'ils sont là ; d'autres armes : `studio armes` |
| `decors` | les lampes des décors éclairent, leurs feuilles laissent passer le corps ; 63 objets de village et de port et 260 autres à prendre avec `studio find` ; d'autres : `studio objets` |
| `vagues` | des vagues de plus en plus fortes sur le bloc `Arene`, un boss, et la meilleure vague de chaque joueur |
| `boss` | des boss qui préviennent : le sol montre la forme du coup avant qu'il tombe, chaque phase est une ligne, un gros coup raté l'étourdit ; trois boss prêts, un bloc `Boss_ID` est la place de l'un d'eux ; mène aussi le boss de `vagues` |
| `donjon` | un donjon en salles, seul ou jusqu'à quatre : un bloc `Donjon_Salon` où l'on choisit la difficulté, des portes qui se ferment puis s'ouvrent quand la salle est vide, coffres, salle calme, boss, sortie ; salles tirées d'une graine, ou celles de la carte par `Salle_N`, `Porte_N`, `Ennemi_GENRE` ; deux groupes jouent chacun chez soi |
| `classement` | les meilleurs de tous les serveurs, du jour, de la semaine et de toujours, pour une monnaie ou un record (`vagues`, `course`, `obby`, ou un script) ; ma place, même loin ; un bloc `Classement_ID` est le panneau, `Marche_ID_1` à `Marche_ID_3` le podium |
| `lieux` | un jeu en plusieurs lieux : groupes, file d'attente entre tous les serveurs, départ ensemble dans un serveur réservé, retour avec son groupe et ses gains ; un seul lieu suffit aussi ; blocs `Voyage_ID`, `Arrivee_ID`, dossier `Lieu_ID` |
| `manches` | des jeux en manches : salon, vote, départ commun, cinq règles prêtes (survivre, trouver le caché, dernier debout, lave, patate chaude), spectateurs, podium et gains ; un bloc `Salon`, et `Manche_ID` par carte |
| `tours` | une défense de tours : chemin `Chemin_N` et places `Socle_N` lus sur la carte, tours à améliorer par deux branches et à revendre, vagues annoncées, base à défendre, seul ou à plusieurs |
| `clients` | des personnes entrent, font la queue et demandent ; on prend, on transforme, on assemble, on sert ; restaurant, hôpital, garage, magasin ou salon ; blocs `Poste_ID`, `Comptoir`, `File_Clients`, `Entree_Clients` |
| `maison` | une maison par joueur : meubles à acheter, poser sur une grille, tourner, déplacer, ranger, vendre ; gardés ; un ami visite, et n'aide que si on l'y autorise ; un bloc `Maison_N` par terrain, `Entree_N` où l'on arrive |
| `heros` | douze tenues à choisir, gardées et vérifiées par le serveur ; visages qui changent et clignent ; marchands par un bloc `Heros_NOM` ; six créatures pour `pets` et `ennemis` ; `studio perso` en fait d'autres |
| `tir` | un jeu de tir dans une arène : cinq armes, première ou troisième personne, chacun pour soi, deux équipes ou une zone à tenir, adversaires quand on est seul ; blocs `Tir_Depart`, `Tir_Zone`, `Tir_Repere`, `Tir_Entree` |
| `arbre` | un arbre d'améliorations pour une longue progression : branches, liens, niveaux, choix qui se ferment l'un l'autre ; trois arbres prêts (`recolte`, `combat`, `course`) ; `Arbre.add(nom, fonction)` pour un effet à soi |
| `cinematique` | des scènes pour un seul joueur : le boss des vagues arrive, la première visite commence (blocs `Vue_1`, `Vue_2`) ; caméra toujours rendue, joueur protégé, les autres jouent ; `zones` s'en sert |
| `camera` | des vues décrites au lieu d'être programmées : épaule, première personne, de haut, de côté, rail, fixe, groupe ; un bloc `Vue_NOM` ou une zone les donne, la plus prioritaire gagne ; passages doux, murs évités, une seule secousse, toujours rendue au joueur |
| `nuit` | le jour on récolte, la nuit on défend : une horloge pour tous, le ciel qui change, des attaques contre le bloc `NuitBase`, à réparer et à renforcer, et le bilan au matin |
| `butin` | ce que laissent ennemis, récoltes et coffres `Butin_GENRE`, seulement pour qui l'a gagné |
| `tycoon` | un terrain par joueur, à un ou plusieurs étages : boutons, machines qui rapportent et qu'un script peut arrêter, tapis, caisses à vider, gains pendant l'absence ; un bloc `Parcelle_N` par terrain |
| `obby` | des étapes dans l'ordre (`Etape_ID`), des pièges `Piege_`, des dalles `Clignote_`, une arrivée, et le retour au dernier point |
| `course` | grille `Grille_ID`, portes `Porte_ID_N`, tours, médailles, `Turbo_`, et le meilleur temps de chaque joueur |
| `echange` | deux joueurs échangent pets et monnaie ; chacun confirme deux fois, rien n'est perdu ni doublé |
| `equipes` | équipes équilibrées, couleurs, points et manches, changement contrôlé |
| `tutoriel` | quelques étapes au premier passage, avec une flèche, jamais revues ensuite |
| `evenements` | gains doublés, objet rare ou boss pour tout le serveur à heures fixes (UTC), avec compte à rebours, bouton pour y aller et calendrier |
| `mesures` | où les nouveaux joueurs s'arrêtent, et d'où vient et où va la monnaie, dans le tableau de bord de Roblox ; aucune donnée personnelle |
| `menu` | un bouton Menu et une grille de tous les écrans ; un écran y entre tout seul |
| `ameliorations` | des niveaux à acheter, toujours plus chers : gains, force, vitesse, saut |
| `rebirth` | recommencer à zéro contre un gain pour toujours, après deux questions |
| `quetes` | quêtes du moment, du jour et succès, avec récompense à prendre ; celles de `Given` commencent quand un personnage les donne |
| `dialogue` | des personnages qui parlent, en bulle ou en bandeau : choix, conditions, cadeaux et quêtes décidés par le serveur ; un bloc `Parler_NOM` ouvre `dialogues/NOM.dialogue`, écrit comme une pièce de théâtre et contrôlé par `studio dialogue` |
| `chemins` | où marcher, calculé d'avance par `studio chemins` et lu sans rien chercher : murs, étages, sauts, chutes, échelles, portes qui s'ouvrent ; des troupes qui s'évitent et passent une porte étroite chacune à son tour ; `ennemis` s'en sert seul |
| `comportement` | des personnages qui se conduisent d'après quelques lignes : garder, suivre, fuir, patrouiller, se cacher, appeler, porter, travailler ; un bloc `Conduite_NOM` est la place de l'un d'eux, `Lieu_NOM` un endroit ; `studio comportement JEU PARTIE --at 12.5` dit pourquoi il fait ce qu'il fait |
| `collection` | l'album de ce que le joueur a trouvé, avec une récompense par palier |
| `musique` | la musique suit le jeu : calme, ennemi proche, combat, boss, victoire, endroit, nuit ; elle change sur le temps fort avec les morceaux de `studio sons musique`, sinon avec un fondu ; un réglage de volume ; muette et sans écran tant que les numéros sont vides |
| `attaques` | douze attaques avec effets, décidées par le serveur ; `studio vfx MonJeu NOM` les dessine, `studio vfx MonJeu fiche` en fait une nouvelle sans code |
| `mouvements` | coups, course, saut, esquive ; outil tenu à deux mains, visée, rechargement ; monter dans un véhicule et le conduire, en R15 et R6 ; `studio anim kits/mouvements NOM` les dessine |
| `sons` | attaques, armes, interface, pets, pièces, combat ; les pas selon le sol avec `mouvements`, les coups selon la matière avec `recolte`, une musique en trois couches qui suit l'action ; muet tant que les numéros sont vides |
| `ressenti` | des coups qui se sentent : chiffre qui saute, éclats, objet qui s'écrase, caméra, vibration ; rien que pour les yeux |
| `reglages` | volumes, moins de mouvements, taille des textes, vibrations ; gardés, dans le menu |
| `langues` | chaque joueur voit le jeu dans sa langue, nombres et pluriels compris ; `studio lang MonJeu` relève les textes et écrit les langues |
| `pixel` | joue les planches de `studio pixel` : bateaux, tourelles, personnages et mer en pixel art, à l'écran ou sur un bloc ; net sur tous les écrans, sans sauter d'image |
| `vehicule` | conduire au clavier, au doigt ou à la manette, le serveur décide ; la tourelle vise, le canon recule, les roues roulent ; pour un modèle de `studio model --place` ou fait de blocs |

Après l'ajout, changer seulement `code/shared/NOMSettings.blood`. Les fichiers appartiennent alors au jeu : `studio.kits` retient les kits ajoutés et la somme de chaque fichier donné : ne pas changer ses lignes `#`. Pour recevoir les corrections faites depuis : `studio add MonJeu --update`, puis `--write`. Ce que l'auteur a changé reste ; un fichier changé des deux côtés à des lignes différentes garde les deux ; aux mêmes lignes, elles sont montrées, et `--keep FICHIER` ou `--take FICHIER` décide. Les lignes `#=` de `studio.kits` sont les textes d'origine : ne pas les toucher. Une partie de `play/` donnée par un kit contrôle ses réglages d'origine : l'ajuster en même temps qu'eux.

Un script du jeu parle à un kit par son module du serveur ; ses fonctions sont en tête du fichier :

```blood
//! luau
namespace quest

pub fn main() {
    let Monnaie = require(game.GetService("ServerScriptService").Monnaie)
    game.GetService("Players").PlayerAdded.Connect({ player =>
        player.Chatted.Connect({ words => if words == "/bonus" { Monnaie.earn(player, 5) } })
    })
}
```

## Brancher un kit sans le modifier

Un fichier de kit changé à la main ne reçoit plus ses corrections. Ce que le jeu veut en plus s'écrit dans un script à lui, dans `code/server/`, qui demande au module du kit. Les mêmes mots partout, quatre formes :

| Forme | La question | Ce que donne la fonction du jeu |
| --- | --- | --- |
| `Kit.on_MOT(f)` | c'est arrivé | rien : sa réponse n'est pas lue. Lancée à part, elle peut attendre et se tromper sans gêner le kit ni les autres |
| `Kit.add_rule(f)` | a-t-il le droit ? | `true` : oui ; `false` : non ; un texte : non, et le joueur le lit. Un seul refus suffit |
| `Kit.add_gain(f)`, `add_power`, `add_bonus` | combien ? | un nombre qui multiplie ; tous se multiplient |
| `Kit.before_MOT(f)` | ça va commencer | rien : elle change la table reçue, pour cette fois seulement. Le kit contrôle ensuite chaque valeur |

```blood
//! luau
namespace crypte

pub fn main() {
    let Server = game.GetService("ServerScriptService")
    let Donjon = require(Server.Donjon)
    Donjon.add_rule({ player, level => return if level != "Hard" || Donjon.wins(player, "Easy") > 0 { true } else { "Beat Easy first" } })
    Donjon.before_start({ plan => if plan.Level == "Hard" { plan.Boss = "Crabe" } })
    Donjon.on_chest({ player, room, gained => print("${player.Name} opens the chest of room ${room}") })
}
```

### Son propre message à côté d'un kit

Deux lignes dans `messages.txt`, à la racine du jeu : `studio play`, `build`, `check` et `make` en font les deux modules, avec les contrôles. Les lignes d'un kit sont dans `code/messages/KIT.txt` : elles arrivent avec lui, sont mises à jour avec lui, et ne se changent pas. Un klaxon pour `vehicule` :

```
klaxonner : joueur vers serveur, 1 par seconde
klaxon : serveur vers joueur, voiture objet Model, léger
```

```blood
//! luau
// code/server/Klaxon.blood
namespace klaxon

pub fn main() {
    let Messages = require(script.Parent.Messages)
    let Conduite = require(script.Parent.VehiculeConduite)
    Messages.on_klaxonner({ player =>
        let voiture = Conduite.vehicle(player)
        if voiture { Messages.klaxon_tous(voiture) }
    })
}
```

```blood
//! luau
// code/client/KlaxonTouche.blood
namespace klaxon_touche

pub fn main() {
    let Messages = require(script.Parent.WaitForChild("Messages"))
    game.GetService("UserInputService").InputBegan.Connect({ input, pris =>
        if !pris && input.KeyCode == Enum.KeyCode.H { Messages.klaxonner() }
    })
    Messages.on_klaxon({ voiture => print("tut tut : ${voiture.Name}") })
}
```

Essayé par `kits/tests/klaxon`. Toujours `let Messages = require(…)` sur sa ligne : `require(…).klaxonner()` passe le module comme première valeur. Les autres formes d'une ligne : [studio/messages](../studio/messages/README.md).

Pour qui écrit un kit : décrire un message quand il part souvent et pèse (`vehicule`, `creuser`). Pour un bouton pressé de temps en temps, `Demandes` coûte moins ; les nombres sont dans ce même README.

### Écrire un kit qui se branche

- **Ordre des valeurs** : le joueur d'abord s'il y en a un, puis de quoi il s'agit (le modèle, son `Id`), puis les nombres. Un appel par joueur, jamais une liste. Une valeur de plus se met à la fin : les scripts déjà écrits marchent encore.
- **Qui refuse** : `add_rule` seulement, et toujours sur le serveur. Il est demandé avant de prendre de l'argent ou une place, puis encore au moment où cela se fait. `on_` arrive trop tard pour refuser.
- **Une règle qui se trompe refuse**, avec un avertissement : une porte payante ne s'ouvre pas par erreur. Un `before_` ou un `add_gain` qui se trompe ne change rien. Aucun des trois ne doit attendre.
- **Pas de fonction à remplacer** (`Kit.allow = …`) : le deuxième script effacerait le premier.
- **Dire ce qui est à qui** : un objet que le kit crée porte un nom à lui, compté chez lui (`Donjon1_Garde2`) ; une partie de `play/` ne vise que ces noms-là. Compter sur `Slime3` casse dans un jeu qui a déjà ses slimes.
- **Un autre écran** : `Screen: false` dans les réglages retire celui du kit ; ce qu'il montrait reste lisible dans les attributs du joueur ou du modèle, nommés dans sa page.
- Chaque fonction a sa ligne dans l'entête du module, et une épreuve dans `kits/tests` qui s'en sert comme un jeu.

Faits ainsi : `donjon`, `boss`, `vehicule`. Dans les kits plus anciens, `add_rule` d'`ennemis` ne connaît que `true` et `false`, sans texte : répondre toujours l'un des deux.

## Limites

- `boutique`, `quetes`, `collection`, `obby`, `course`, `zones`, `quotidien`, `sac`, `arbre`, `ameliorations`, `clients`, `tours`, `tycoon`, `manches`, `nuit`, `maison`, `echange`, `codes`, `butin`, `pets`, `recolte`, `heros`, `evenements` et `rebirth` ont besoin du `monnaie` d'aujourd'hui (`Annonces`, `Nombres`). Dans un jeu plus ancien : `studio add JEU --update --write` avant d'en ajouter un.
- `boutique` : l'attribut `Owned_ID` n'existe pas tant que le joueur n'en a aucun. Écrire `(GetAttribute(...) || 0) > 0` marche dans tous les cas.
- `ameliorations` : l'attribut `Level_ID` n'existe pas tant que le joueur n'a aucun niveau.
- `creuser` : une seule mine par carte, posée droite. Un objet enfermé dans le bloc `Mine` est retiré, avec un avertissement. Le robot ne sait pas encore creuser.
- `codes` : ne jamais écrire un code dans `code/shared`, ni reprendre le nom d'un ancien code. Un inviteur absent reçoit son merci à sa prochaine visite. Pour la bannière de récompense de Roblox : Creator Hub, Engagement, Referral Rewards ; elle doit dire la même chose que `AmisSettings`.
- `classement` : un joueur est écrit une fois par minute au plus, et chaque classement a trois listes : compter trois minutes par classement avant que les autres serveurs voient tout. Un serveur qui s'arrête écrit tout d'un coup. Roblox ne donne que 5 lectures de liste par minute, plus 2 par joueur : peu de classements se lisent plus souvent. Au-delà de `Deep` places, le joueur lit « 300+ ». Jours et semaines changent à minuit UTC. Une monnaie compte ce qui est gagné depuis l'ajout du kit. `Classement.forget(numéro, jours)` retire un joueur qui le demande.
- `sauvegarde` écrit dans ses propres entrées. Elle ne lit pas l'ancienne sauvegarde d'un jeu existant.
- `sauvegarde` ne peut pas garder ce qui suit la dernière écriture d'un serveur arrêté net (`AutosaveSeconds` au plus), ni une visite commencée pendant une panne du DataStore : un bandeau le dit au joueur. Après un arrêt net, le joueur attend `LoadSeconds`, puis reprend sa dernière sauvegarde. Un joueur parti pendant une panne est réessayé pendant `LockSeconds`.
- `sauvegarde` : pour changer un nom en ligne, une ligne de plus dans `Before`, sans retirer les anciennes. Deux noms échangés ne reviennent pas droits si le joueur repasse par un ancien serveur : redémarrer les anciens serveurs.
- `direct` : publier, puis dans le Creator Hub « Restart Servers », versions dépassées seulement, avec un délai d'une minute ou plus. Sans délai, pas d'annonce : `sauvegarde` écrit tout le monde à l'arrêt. Pour écarter, activer `BanningEnabled` de `Players` dans Roblox Studio. Un jeu de groupe n'a aucun responsable tant que la liste est vide.
- `monnaie` : `Monnaie.give(player, 10, (), true)` est de l'argent déplacé (échange, remise à zéro), pas gagné. `Monnaie.on_gain({ player, more, name => … })` est appelé après chaque somme vraiment gagnée. Si une autre monnaie devient la première, chacune garde son solde, à condition que le joueur soit venu une fois avec cette version du kit.
- `zones` n'entre pas dans le `menu` : son bouton montre l'objectif. Pour une tuile à la place : `Screens: Table { Zones: "Zones" }` dans MenuSettings ; le bouton est alors caché.
- `rebirth` avec `"Boutique"` dans `Reset` garde les objets payés en Robux. Ceux achetés avant cette version du kit ne sont pas connus et repartent. Un objet `Many` payé, utilisé, puis racheté en monnaie du jeu peut rester une fois.
- Un rebirth peut être contourné : avec `echange`, un joueur confie sa monnaie à un ami et la reprend après.
- `equipes` : changer de serveur remet à zéro l'attente entre deux changements.
- `vagues` : hors de l'arène, un joueur et les ennemis de la vague s'ignorent. `Again: true` rejoue une vague finie par le temps au lieu de passer à la suivante.
- `produits` prend `ProcessReceipt`, qui n'existe qu'une fois par jeu : `studio add` refuse si un script l'utilise déjà.
- Les œufs payés en Robux sont fermés aux joueurs pour qui Roblox les interdit. Le simulateur ne sait pas jouer ce refus.
- La partie `Vagues.play` compte sur les deux places de Slime de la carte d'exemple : ajuster les numéros si on en ajoute.
- Changer de serveur remet à zéro l'attente d'un coffre du kit `butin`.
- `echange` ne marche que si la sauvegarde des deux joueurs est chargée : dans Roblox Studio, autoriser l'accès aux DataStore. Il échange la première monnaie seulement. Il écrit directement dans la partie `Pets` de la sauvegarde : si `Pets.List` change de forme, changer aussi `Echange.blood`.
- `tutoriel` ne se montre pas à un joueur dont la sauvegarde n'est pas chargée.
- `maps/Evenements.scene` est un exemple, à remplacer.
- `enligne` : suit en cours de partie ce qu'un kit lit au moment de servir (les prix). Ce qu'un kit a copié au départ ne change qu'au prochain serveur. Un écran se réécrit s'il utilise `Nombres.on_language`, avec le `monnaie` d'aujourd'hui. Deux prix à la fois : seulement dans `boutique` ; ailleurs, un script lit `Enligne.value(joueur, "prix_bottes")`. Le kit ne se sert pas des essais de Roblox (Experiments) : il partage lui-même les joueurs.
- `mesures` n'envoie rien depuis Roblox Studio : il écrit dans la sortie ce qui partirait. Retirer de `Steps` les étapes que le jeu n'a pas avant la première publication, puis ne plus changer l'ordre. Un joueur venu avant l'ajout du kit n'est pas compté comme nouveau.
- Avant de publier, essayer une fois dans Roblox Studio avec l'accès aux DataStore autorisé.

## La place de chaque carte d'exemple

Le sol d'un jeu neuf va de -32 à 32 en X et de -20 à 20 en Z. Chaque carte d'exemple a ses rectangles à elle, « X de..à, Z de..à », chemin compris : aucun n'en touche un autre, et tous les kits tiennent ensemble dans un jeu. Un nouveau kit écrit d'abord sa ligne ici, sur une place libre ; `build/studio proof "kits/samples apart"` refuse un bloc hors de sa place et deux places qui se croisent.

| Kit | Sa place |
| --- | --- |
| `actions` | 160..210, 60..110 |
| `armes` | -22.5..-4.5, 15.5..18.5 |
| `boss` | -24..-19, 20..114 ; -66..6, 114..166 |
| `butin` | -27.5..-23.5, 14.5..17.5 |
| `camera` | 150..206, -30..40 |
| `classement` | -20.5..-8.5, -19.5..-12.5 |
| `clients` | 26..32, 20..54 ; 27..71, 54..96 |
| `collection` | -30..-28, 16..18 ; 28..30, 16..18 ; 28..30, -18..-16 |
| `comportement` | 220..380, -60..60 |
| `course` | 32..80, -4..4 ; 80..140, -40..40 |
| `creuser` | -56..-32, -20..-14 ; -56..-50, -28..-20 ; -82..-50, -60..-28 |
| `donjon` | -30..-25, 20..94 ; -32..-30, 86..94 ; -56..-32, 86..112 |
| `ennemis` | 32..72, 12..52 |
| `evenements` | -13..13, 5..7 ; -1..1, -11..-9 |
| `lieux` | 18..30, 8..14 ; 400..460, -30..70 |
| `maison` | -39..-32, 14..20 ; -39..-31, 20..60 ; -123..-32, 44..84 |
| `manches` | 32..54, -12..-6 ; 46..54, -62..-12 ; 48..92, -102..-62 ; -48..168, -260..-160 |
| `nuit` | 32..79, 5..11 ; 73..79, 11..54 ; 74..140, 54..120 |
| `obby` | -98..-32, -12..-6 ; -104..-96, -85..-6 |
| `recolte` | -17.5..-5, -7..1.5 ; 5..17.5, -7..1.5 ; -8.4..8.4, -17..-13 |
| `sac` | 9..15, 13..17 |
| `tir` | -31..-25, -9..-3 ; -245..-126, -13..73 |
| `tours` | 32..44, -20..-14 ; 36..44, -63..-20 ; -46..46, -122..-62 |
| `tycoon` | 0..8, 20..48 ; -18..26, 48..92 |
| `vagues` | -40..-32, -4..4 ; -88..-40, -5..43 |
| `zones` | -32..32, -48..-20 ; -3..3, -1..5 |

## Ajouter un kit

Le plus court : `build/studio kit neuf` montre une fiche, `build/studio kit neuf FICHE kits/NOM` en fait tout ce qui suit, et `build/studio kit verifie kits/NOM` le contrôle ([docs/KITS.md](../docs/KITS.md)). À la main :

`kits/NOM/kit.txt` : une phrase, puis `needs KIT`, `alone MOT` (un nom que le jeu ne peut utiliser qu'une fois) et `set RÉGLAGE explication`. Ses fichiers vont dans `code/`, `ui/` et `play/`. Ses épreuves vont dans `kits/tests/NOM`, puis `build/studio proof kits`. Après un texte changé dans un kit : `build/studio lang kits` ; `missing` doit rester à 0, sinon remplir `kits/langues/textes.csv`.

Un écran n'a pas de bouton permanent : son script donne à son ScreenGui les attributs `MenuName` (texte) et, au choix, `MenuOrder` (nombre) et `MenuBadge` (`true` ou un nombre : une marque rouge). Il s'ouvre quand l'attribut `OpenPanel` du joueur prend son nom, se ferme quand il en prend un autre, et y écrit "" quand le joueur le ferme. Sans le kit `menu`, il garde son bouton `Open` ; le menu le cache et reprend son dessin `Open.Icon`, ou à défaut un enfant caché du ScreenGui nommé `MenuIcon`. Tant qu'un écran a sa tuile, il porte l'attribut `InMenu`. Une partie ouvre donc l'écran par `open Ana NOM`, pas par ce bouton.
- `nuit` : avec `ennemis`, un attaquant part au plus à 12 secondes de marche de la base, même si `NuitEntree` est plus loin ; laissé 5 secondes sans coup, il reprend sa vie. Qui n'est plus là au matin n'a ni bilan ni récompense.
- `maison` : ne plus changer `Grid` ni les `Id` une fois le jeu en ligne. Pas d'étage. `Travel: false` retire les boutons qui déplacent le joueur.

À la manette, le choix reste dans la fenêtre ouverte : sur `Panel`, `SelectionGroup = true` et `SelectionBehaviorUp`, `Down`, `Left`, `Right` à `Stop`. À l'ouverture, si une manette est tenue, `GuiService.SelectedObject` prend le premier bouton utile ; à la fermeture, il revient au bouton qui a ouvert, ou à `Menu.Open`, et reste vide s'il l'était. Une liste refaite rend le choix à la même ligne. Copier `seen` et `aim` de `kits/boutique/code/client/BoutiqueScreen.blood` ; `studio ux` le contrôle (`tous.sortie`, `tous.premier`).
