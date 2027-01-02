# `studio messages` : ce qu'un joueur envoie, décrit une fois et toujours contrôlé

Une ligne dans `messages.txt` décrit un message. L'outil en écrit les deux côtés : le joueur envoie, le serveur ne reçoit que ce qui est juste.

```
acheter : joueur vers serveur, objet un de Boutique, nombre entier 1 à 99, 5 par seconde
score : serveur vers joueur, rouge entier 0 à 1000, bleu entier 0 à 1000
```

```
// code/client/…                                    // code/server/…
let Messages = require(script.Parent.Messages)      let Messages = require(script.Parent.Messages)
Messages.acheter("Boots", 3)                        Messages.on_acheter({ player, objet, nombre => … })
Messages.on_score({ rouge, bleu => … })             Messages.score(player, 3, 1)   Messages.score_tous(3, 1)
```

```sh
build/studio messages JEU              # écrit les deux modules ; lit aussi les messages écrits à la main
build/studio messages JEU --voir       # la même réponse, sans rien écrire
build/studio messages JEU --parties    # joue les parties : combien de messages, quelle taille, quel rythme
build/studio messages JEU --json
```

Sortie 2 : une ligne ou un message à corriger. `studio build`, `check`, `play` et `make` refont les deux modules avant de commencer, et s'arrêtent sur une ligne fausse. Un jeu sans `messages.txt` ne lance rien et garde ses octets.

## Une ligne

`NOM : joueur vers serveur, VALEUR, VALEUR…, OPTIONS`. Une valeur est un nom, puis ce que c'est :

| Écrire | Passe seulement |
| --- | --- |
| `nombre entier 1 à 99` | un nombre entier dans ces bornes |
| `force nombre 0 à 1` ou `… à 0.01 près` | un nombre ; avec « près », moins d'octets dans un tampon |
| `fort oui ou non` | |
| `mot texte 20`, `mot texte 3 à 20` | un texte de tant d'octets, en UTF-8 juste (sinon une sauvegarde s'arrête) |
| `sens un de haut ou bas` | un de ces mots |
| `objet un de Boutique` | un `Id` de la liste `Items` de `BoutiqueSettings`, ou une clé d'un module de `code/shared` |
| `ici point`, `vers direction` | un `Vector3` sans infini ; de longueur 1 |
| `coffre objet Model` | un objet de cette classe, qui existe pour le serveur |
| `ami joueur`, `cible autre joueur` | un joueur encore là ; pas lui-même |
| `noms liste de 1 à 10 texte 12` | une liste sans trou, chaque valeur contrôlée |

Après un objet, un point ou un joueur, `à 12` : à 12 pas au plus de son personnage. Après un objet, `dans Coffres` : sous un dossier ou modèle de ce nom dans la carte ; `à lui` : dans son sac ou son personnage, ou sous un objet dont l'attribut `OwnerId` ou `Owner` est le sien. À la fin, `facultatif` : la valeur peut manquer.

| Option | |
| --- | --- |
| `5 par seconde`, `1 toutes les 3 s` | le rythme de chaque joueur ; 10 par seconde si rien n'est dit |
| `répond` | le joueur attend ce que rend la fonction du serveur ; un refus rend `nil` |
| `léger` | peut se perdre, pour ce qui part sans arrêt ; refusé à la construction s'il peut passer 1000 octets |
| `serré`, `simple` | impose l'envoi ; sinon l'outil choisit |

Un refus n'arrive jamais au jeu. Il est compté dans `Messages.Refused.acheter`, dit dans le journal en essai (`Messages.acheter, refusé 1 fois de Mia : nombre : entier 1 à 99, reçu 120`), et donné à `Messages.on_refused({ player, name, why => })`. Le module du joueur ne laisse pas partir non plus une valeur fausse.

L’outil relit les appels : valeur oubliée ou en trop, mot hors de la liste, nombre hors des bornes ; `studio check` le dit aussi, avec les noms faux. Il dit enfin le message que personne n’écoute.

## Un jeu écrit à la main

Chaque `RemoteEvent` et `RemoteFunction` : d'où il part, qui le reçoit, et `!` devant ce que le serveur utilise sans l'avoir regardé.

| | |
| --- | --- |
| `gardé`, `compté`, `lu comme un objet`, `renvoyé à tous`… `sans regarder ce que c'est` | aucun contrôle sur tout le chemin, d'une fonction à l'autre |
| `nombre … sans borne` | le type est vu, pas la taille |
| `borné, mais NaN passe` | `if n < 1 \|\| n > 9 { return }` laisse passer `0/0` |
| `?` | la valeur part là où la lecture ne suit pas : rien n'est affirmé |
| `·` | aucun rythme demandé |

Un contrôle trouvé n'importe où sur le chemin suffit : un contrôle dans une seule branche, ou après coup, passe donc inaperçu. Ni « à lui » ni la distance ne sont jugés ici. Un rapport vide ne prouve rien.

## Serré ou simple

Vingt messages (`essai/vingt.txt`), chacun envoyé vingt fois, comptés par les vrais programmes. Octets en moyenne, selon le barème de `studio/sim` ; instructions des deux côtés ensemble, sans le rythme ni la distance, qui sont les mêmes.

| Message | octets simple | octets serré | instr. simple | instr. serré | choisi |
| --- | --- | --- | --- | --- | --- |
| acheter | 16,5 | 9,5 | 74 | 120 | simple |
| ramasser | 9 | 9 | 74 | 74 | simple |
| ouvrir | 9 | 9 | 79 | 79 | simple |
| voter | 9 | 3 | 56 | 76 | simple |
| viser | 13 | 14 | 60 | 99 | simple |
| tirer | 36 | 28 | 120 | 200 | simple |
| conduire | 28 | 9 | 100 | 151 | serré |
| frapper | 15 | 12 | 95 | 118 | simple |
| donner | 27,8 | 25,1 | 113 | 172 | simple |
| poser | 36,4 | 6 | 103 | 131 | serré |
| ranger | 117 | 26 | 437 | 481 | serré |
| nommer | 12,8 | 13,8 | 51 | 95 | simple |
| tracer | 177 | 153 | 417 | 712 | simple |
| regler | 25 | 6 | 122 | 184 | serré |
| sauter | 0 | 0 | 26 | 26 | simple |
| fabriquer | 52 | 33,9 | 245 | 378 | serré |
| score | 27 | 8 | 40 | 88 | serré |
| annonce | 14,5 | 15,5 | 29 | 95 | simple |
| carte | 107 | 14,5 | 196 | 385 | serré |
| etats | 265 | 148,5 | 368 | 914 | serré |

Un tampon coûte toujours des instructions. Il est pris s'il gagne au moins huit octets et un tiers du message. Un objet ou un joueur voyage à côté du tampon. Un `un de Liste` voyage en texte, pas en numéro : deux listes qui ne seraient pas les mêmes des deux côtés donneraient un autre objet sans rien dire.

## Les kits

Une ligne d'un kit est dans `code/messages/KIT.txt`, celles du jeu dans `messages.txt` : un seul module pour toutes. Un nom écrit des deux côtés est dit, avec les deux fichiers ; `studio add` refuse avant d'écrire si le jeu a déjà un `Messages` à lui, ou une ligne fausse dans `messages.txt`.

Ce qu'un tricheur peut envoyer, kit par kit : lu dans le code un par un, puis par l'outil et par `studio robot`.

| Kit | Contrôlé par le serveur | Ce qui restait |
| --- | --- | --- |
| `armes`, `attaques` | rythme, type, point sans infini, arme possédée | **trou, corrigé** : l'attaque d'une arme se demandait aussi à `attaques`, chacun avec son attente ; deux attaques dans une seule. L'attente est maintenant à `attaques` (`Attaques.rested`, `rest`), épreuve `armes/Twice` |
| `vehicule` | qui conduit, nombres bornés | aucun rythme sur les deux messages ; décrit : 60 et 5 par seconde |
| `course` | « leave » seul, sans effet hors d'une course | aucun rythme, rien à y gagner : laissé |
| `tir` | rythme, type, tête connue, mur, munitions, cadence, passé borné | viser moins de 0,3 s à chaque tir donne la précision sans ralentir. Non corrigé : le voir demanderait de juger la marche sur un temps plus court que le retard d'un joueur honnête |
| `creuser` | bloc, distance, mur, outil, rythme du réglage | rien |
| `echange` | rythme, qui, montant, compagnon à lui, version de l'offre, deux accords | rien |
| `maison` | rythme, parcelle, droit, distance, place libre, paiement | rien |
| `pets`, `boutique`, `ameliorations`, `arbre`, `heros`, `zones`, `quetes`, `rebirth`, `collection`, `clients`, `quotidien`, `produits`, `equipes` | rythme, `Id` connu, prix lu ici, état du joueur | rien |
| `codes` | un essai toutes les 2 s, un à la fois, usages comptés en ligne | rien |
| `sac`, `tours` | rythme, objet possédé, distance, rangs bornés | rien |
| `donjon`, `manches` | rythme, présence au salon, choix de 1 à 3 | rien |
| `dialogue`, `cinematique` | rythme, numéro de la scène et du tour, abri compté | rien |
| `ennemis`, `boss`, `vagues`, `comportement` | rythme, distance, mur, garde : pas de parade en rafale | rien |
| `mouvements`, `actions` | dix par seconde, durée tenue mesurée ici | rien |
| `evenements`, `obby`, `tutoriel`, `musique`, `reglages` | rythme, `Id` ou valeur connue | rien |
| `console` | seulement les responsables, 20 par seconde | rien |
| les autres | rien ne vient du joueur, ou par le tchat de Roblox | rien |

Un script du jeu qui écoutait lui-même `VehiculeHands`, `VehiculeMove`, `CreuserDig`, `CreuserUp`, `CreuserHit`, `CreuserGain` ou `CreuserSay` passe par `Messages` : ces objets n'existent plus dans un kit mis à jour.

« Rien » veut dire rien trouvé, pas rien à trouver.

Décrire un message d'un kit ne vaut que s'il part souvent et pèse. Mesuré sur les parties des épreuves :

| Kit | Lignes du kit | Octets | Instructions |
| --- | --- | --- | --- |
| `vehicule`, décrit | -10, et 3 lignes de messages | où il est : 156 → 62, vingt fois par seconde et par véhicule pour chaque joueur ; les mains : 26 → 8 | environ +460 par envoi, sur 9 700 pour la route ; +90 au départ |
| `creuser`, décrit | -16, et 5 lignes de messages | un coup, à chaque joueur autour : 54 → 18 | environ +310 par coup et par joueur ; +97 au départ |
| `boutique`, essayé puis laissé | -5, et 1 ligne | 7 → 7 | +20 par achat, +116 au départ |

Le jeu reçoit aussi les deux modules : 250 lignes pour `creuser`, 143 pour `boutique`. Les kits à boutons (`echange`, `maison`, `pets`, `quetes`…) ressemblent à `boutique` : leur contrôle tient en deux appels à `Demandes`, et le reste est la règle du jeu, qu'aucune ligne ne décrit. `tir` garde le sien : un tir porte surtout deux `Vector3`, qu'un tampon n'allège que d'un octet chacun. `creuser` garde aussi son rythme à la main : il vient du réglage `PerSecond`.

## Preuves

`game_tests.blood`, avec les vrais programmes ; `messages_tests.blood` pour la lecture.

| | |
| --- | --- |
| Mille messages faux pour chaque message décrit, en envoi choisi puis tout serré (un tricheur qui n'utilise pas le module, des tampons coupés, allongés, au hasard) | aucun n'arrive au jeu ; les bons arrivent tous, avec les mêmes valeurs |
| Chacun des 87 contrôles du serveur, retiré | 86 vus ; le dernier fait double emploi avec la distance |
| 22 serveurs qui oublient un contrôle et leurs jumeaux, en Blood et en Luau | 22 vus, aucun jumeau accusé |
| Les kits, un par un ; les six jeux ; les jeux de `tests/pieges` et `tests/pieges-deux` | aucune fausse alarme |
| Les kits ensemble, leurs contrôles de type retirés | 10 valeurs dites, 4 en doute ; les autres passent encore par une liste |
| Un jeu sans `messages.txt`, lu et construit | mêmes octets |
| Un kit écrit à la main devient un kit décrit : mise à jour, réglage gardé, `undo`, ligne du jeu à côté, nom pris, retour en arrière (`forge`, « a kit that describes its messages ») | tenu |

## Ce qui n'est pas prouvé

- Rien n'a été essayé dans Roblox. Les octets suivent le barème du simulateur, pas une mesure du réseau.
- Les 22 serveurs fautifs ont été écrits par l'auteur de l'outil.
- `sauter` n'a aucune valeur : rien ne peut y être faux, seul son rythme est contrôlé.
- « à 12 » mesure là où le serveur voit le joueur, sans marge pour son retard : compter quelques pas de plus.
- Une liste changée par un script après le départ du jeu n'est pas relue.

L'idée d'un fichier qui décrit chaque message et d'où sortent les deux modules vient de Zap et de Blink (MIT) ; leur code n'a pas été repris.
