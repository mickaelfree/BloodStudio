# Simulateur

Joue un jeu complet sans Roblox. Horloge virtuelle et hasard fixe : même partie, même résultat.

Deux moteurs, avec les mêmes parties et le même résultat à lire :

| Jeu | Fonction | Moteur |
| --- | --- | --- |
| Écrit en Blood | `program` | `runtime.blood` |
| Existant, écrit en Luau par d'autres | `existing` | `existing_*.blood` |

## Un fichier `play/*.play`

```
join Mia                              arrive dans le jeu
touch Mia Coin0                       va toucher un bloc
click Mia Hud.Buy                     clique sur un bouton
wait 5                                laisse passer cinq secondes
leave Mia                             quitte le jeu
give Mia Coins 500                    reçoit cette somme, sans la gagner
repeat 10 touch Mia Coin0             la même action, 200 fois au plus
expect-stat Mia Coins 1               valeur dans leaderstats
expect-text Mia Hud.Goal 1 / 5 COINS  texte affiché
expect-log Mia wins                   ligne écrite par print
expect-part Coin1                     bloc présent, sur le serveur ou chez un joueur
expect-missing Coin0                  bloc absent partout
expect-seen Mia Coin1 Transparency 0.5   ce que Mia voit ; `server` à la place de Mia : le serveur
expect-seen Mia Players/Leo/leaderstats/Coins Value 3   un chemin depuis le jeu ; `@Prix` est un attribut
expect-seen Mia Coin1                 présent pour Mia
expect-unseen Leo Coin1               absent pour Leo
```

### Une règle à chaque instant : `always`

```
always stat Mia Coins >= 0            à partir d'ici et jusqu'à la fin, après tout ce que fait le jeu
always stat * Bag <= Room             `*` : chaque joueur ; la limite peut être un autre nom
always stat Mia HP <= 100             la vie ; signes : < <= > >= =
always sum Coins same                 la somme de tous les joueurs : un échange ne crée ni ne détruit rien
```

Un score qui passe de 10 à -50 pendant deux dixièmes de seconde échappe à `expect-stat`, qui regarde une fois. L'échec donne la première faute : `always stat Mia Coins >= 0: Mia has -50 at 4.00 s, after click Mia Hud.Buy`.

- Le nom est cherché dans `leaderstats`, puis dans les attributs du joueur, puis dans une valeur posée sous lui.
- `sum` compte à partir de sa ligne : l'écrire une fois les sommes chargées. Arriver, partir et `give` ne comptent pas comme une faute.
- Un changement défait avant que le script n'attende n'est vu de personne, ni d'ici ni d'un joueur.
- Une règle dont le nom n'existe chez personne échoue : elle n'a rien prouvé.

`play/promesses.txt` dit ce que le jeu tient dans **toutes** ses parties ; un kit écrit les siennes dans `play/KIT.promesses`. Une partie contrôle `always` et `limit` ; `studio robot` essaie chaque ligne (`studio/robot/README.md`).

```
always stat * Coins >= 0
limit Bag 10                          la même chose que always stat * Bag <= 10
price Epee 25 Coins                   le premier achat prend exactement cela
gives Rocher 2 Coins                  la première récolte
lasts Bouclier 30                     en secondes, une fois pris
kept Coins                            gardé quand on part et revient ; lost Score : perdu
death kept Coins                      gardé après une mort ; death lost Score : perdu
shared Vague                          le même nombre pour tous ; own Coins : à chacun le sien
```

Pour les cas difficiles :

```
images 144                            première ligne seulement : les écrans font 144 images par seconde, de 15 à 240 (60 sans cette ligne)
close                                 le serveur s'arrête : les fonctions de BindToClose sont appelées
datastore fail 3                      les 3 prochains appels au DataStore échouent (0 : plus aucun)
datastore slow 2                      chaque appel au DataStore prend 2 secondes (0 : tout de suite)
config prix 50                        une valeur changée en ligne (ConfigService) ; `-` la retire ; nombre, true, texte ou JSON
config off                            Roblox ne répond plus aux configs ; `config on` : il répond de nouveau
policy Mia ArePaidRandomItemsRestricted true   réponse de PolicyService pour ce joueur, à écrire avant `join`
```

`date`, `datastore`, `config` et `policy` ne prennent pas de temps. Écrites avant la première action, ces lignes sont vues pareil par `studio play`, `studio replay`, un film et la page des arrêts : les scripts trouvent `date` en démarrant, et les autres juste après leur premier passage (`studio/sim/opening.blood`, épreuve `studio/replay/start_tests.blood`). `config` : jeu existant ou en Blood exact ; les essais de Roblox (experiments) ne sont pas joués, `GetConfigForPlayerAsync` donne la même valeur à tous. Sans `close`, les fonctions de `BindToClose` sont appelées à la fin de la partie, joueurs présents, avec 30 secondes au plus.

Pour un jeu existant seulement (tout jeu fait par `studio new` ou `studio game` en est un) :

```
date 2027-10-31 20:00                 la date, en UTC ; sur les premières lignes, celle où le jeu démarre (sans elle : 14 novembre 2023)
date +8h                              la date saute, sans jouer chaque image ; `s`, `m`, `h` ou `d`. Ce qui attend attend encore autant
save Ana v1                           avant `join` : ce qu'Ana a gardé, l'exemple `saves/v1.json` de `studio sauve`
save Ana {"Money":{"Amount":7}}       la même chose, écrite ici
expect-save Ana Money.Amount 50       ce que le kit `sauvegarde` a écrit pour elle : après son départ, ou une sauvegarde automatique
use Mia Sword                         outil, ProximityPrompt ou ClickDetector
hold Mia Right+Space*6 Right*18 -*6   des touches tenues ensemble, chaque groupe pendant ce nombre de soixantièmes de seconde ; `-` : aucune. Chaque image en voit exactement autant
streaming yes 64 256                  avant le premier join : la carte arrive par morceaux ; `no` : entière
network Mia slow 0.5                  ses messages, dans les deux sens, et ce que les scripts du serveur changent mettent une demi-seconde (60 au plus)
network Mia lose 1                    le prochain message qu'elle envoie est perdu
network Mia miss 1                    le prochain message qu'elle reçoit est perdu
network Mia repeat 1                  son prochain message arrive deux fois
key Mia E                             touche de Enum.KeyCode, ou MouseButton1
open Mia Quetes                       ouvre cet écran par l'attribut OpenPanel, comme le kit menu
say Mia /shop                         message dans le chat
console Mia vague 10                  une ligne du kit console, pour arriver d'un coup au moment à essayer
buy Mia 501                           achète un produit ou un pass, sans payer
buy Mia 501 lost                      Roblox perd la première réponse qui l'accorde, et redemande avec le même numéro
buy Mia 501 again                     le dernier reçu de ce produit revient, avec son numéro, même déjà accordé
reset Mia                             meurt et réapparaît
touch Mia Workspace/Map/Door[2]       un chemin de tree.txt fonctionne aussi
go Mia 12 3 -40                       se place à cet endroit, sans rien toucher ; tombe s'il y a un sol plus bas
go Mia 12 30 -40 fly                  y reste en l'air, comme un tricheur qui vole
send Mia Buy "Epee" 2                 envoie elle-même ce message au serveur, comme un client modifié
also touch Leo Coin0                  au même instant que l'action d'avant
friends Mia Leo                       Mia et Leo sont amis sur Roblox, à écrire avant `join`
invited Leo Mia                       Leo vient par l'invitation de Mia (`ReferredByPlayerId`), à écrire avant son `join`
language Mia fr-fr                    la langue de ce joueur, à écrire avant `join`
```

Un achat non accordé est redemandé avec le même numéro au prochain achat du joueur ou à son retour, jamais après un délai.

`give` passe par le kit `monnaie` s'il est là, sinon il ajoute au score. Un nom inconnu ou un joueur pas encore chargé est une erreur.

`touch` ne marche pas : il pose le joueur sur l'objet. Si aucun corps n'aurait pu y aller, la partie le dit, sans rater, une fois par objet : `warn: touch Ana Ore: nobody can walk, jump or fall there, from 0 4.5 10 to 0 2.5 -12: closed in by W1, W2, W3, W4`. La vraie marche reste `MoveTo`, et `studio robot`. Ce qui aide le joueur est compté large (il saute un peu plus haut et plus loin qu'en vrai) ; rien n'est dit s'il y a un doute : terrain, échelle (`TrussPart`), sol qui a bougé, trop de blocs. Un téléporteur n'est pas connu : sur une île sans pont, la ligne veut dire « pas à pied ». Sur les 987 parties essayées, 31 la reçoivent, toutes vers une île ou un étage sans accès, et aucune dans un jeu de `games/`.

Chaque arrivée, contact, clic ou autre action prend une seconde. Un contrôle se fait une demi-seconde après.

## Plusieurs serveurs

Pour un jeu existant ou un jeu avec des kits. Sans la première ligne, rien ne change : un voyage est une ligne du journal et le joueur reste.

```
servers 20 30                         première ligne : plusieurs serveurs ; 20 et 30 sont d'autres lieux du jeu, 1 celui où l'on arrive
server Bob 2                          avant son `join` : Bob arrive dans le deuxième serveur
travel Bob fail 1                     son prochain voyage ne part pas (TeleportInitFailed) ; `all` à la place de Bob : n'importe qui
travel Bob late 5                     il arrive cinq secondes après les autres
travel all error 2                    les deux prochains appels à TeleportAsync sont des erreurs
memory fail 3                         les 3 prochains appels à la mémoire commune échouent ; memory slow 2 (marche aussi sans `servers`)
on 2 close                            le deuxième serveur s'arrête ; aussi restart, expect-part, expect-missing, expect-seen, expect-unseen
expect-server Ana 2                   le serveur où elle est, dans l'ordre où ils sont nés
expect-together Ana Bob               dans le même serveur
```

`travel` sait aussi `stuck` (Roblox dit oui et rien ne se passe), `lost` (parti, jamais arrivé) et `cross` (l'ancien serveur voit le départ quatre secondes après).

- Chaque serveur est le moteur entier, une fois de plus : scripts, `_G`, joueurs et images à lui. Ils avancent ensemble, celui qui a le travail le plus proche d'abord. Seuls passent de l'un à l'autre `DataStoreService`, `MemoryStoreService`, `MessagingService` et les joueurs.
- Une action va au serveur où est son joueur. Un voyage dure deux secondes. Un groupe parti d'un même appel arrive dans le même serveur. Un serveur vide se ferme après cinq secondes, avec `BindToClose`, sauf le premier.
- `TeleportAsync`, `TeleportOptions` (réservé, serveur précis, données), `GetJoinData`, `TeleportInitFailed`, l'ancien `Teleport` d'un client : ses données n'arrivent pas au serveur, comme chez Roblox. `MemoryStoreService` : cartes triées et cartes simples, durées, 32 Ko par valeur, limite de demandes par minute.
- Une valeur changée par `UpdateAsync` l'est d'un seul coup : deux serveurs ne se croisent jamais au milieu.
- Pas là : files `GetQueue`, serveurs privés payés (`VipServerId`), écran de voyage, la fenêtre et `studio film` avec plusieurs serveurs. L'image montre le premier serveur.

Pages suivies : [changer de lieu](https://create.roblox.com/docs/projects/teleport), [TeleportOptions](https://create.roblox.com/docs/reference/engine/classes/TeleportOptions), [mémoire commune](https://create.roblox.com/docs/cloud-services/memory-stores). Épreuves : `places_tests.blood`.

## Un monde par joueur

Dans les deux moteurs, le serveur et chaque joueur ont leur copie du jeu, comme sur Roblox.

- **Ce qu'un joueur change reste chez lui** : propriété, attribut, tag, nom, place dans l'arbre, création, destruction. Ni le serveur ni les autres ne le voient.
- **Ce que le serveur change arrive chez tous**, par-dessus ce qu'un joueur avait changé. Si le serveur écrit la valeur qu'il avait déjà, rien ne part. S'il range A dans B alors que le joueur avait mis B dans A chez lui, le déplacement du joueur est défait.
- **Caché aux joueurs** : le contenu de `ServerStorage` et `ServerScriptService`, et le `PlayerGui` des autres. **Caché au serveur** : `PlayerScripts`.
- **Le personnage obéit à son joueur** : sa position, sa vitesse, `Jump`, `Sit`, `MoveTo`, ses outils et sa mort arrivent au serveur. Le reste (`WalkSpeed`, une blessure) reste chez lui. De même pour la position d'une pièce donnée par `SetNetworkOwner`.
- **Ce qui remonte encore sans message** : ce qui est à la ligne d'avant, `ChangeState`, `Humanoid:Move` (sa `MoveDirection` est dite « NotReplicated » par Roblox : pas confirmé) et le clic d'un bouton copié de `StarterGui`. Rien d'autre dans ce que `body_tests.blood` essaie : ni vie, ni attribut, ni tag, ni taille, ni soudure, ni `Gravity`. Les groupes de collision ne se changent que [depuis le serveur](https://create.roblox.com/docs/reference/engine/classes/PhysicsService) : une erreur le dit.
- **Un message** copie les tables et perd les fonctions, les métatables et les objets que l'autre côté n'a pas. Une table qui a un rang 1 est une liste : ses noms sont perdus, avec un avertissement. Sans rang 1, toutes ses clés deviennent des textes : `gold[1234]` arrive en `gold["1234"]` ([mesuré par des développeurs](https://devforum.roblox.com/t/678499), pas dans la documentation).
- `BindableEvent`, `BindableFunction`, `_G` et les modules restent sur leur ordinateur. Un joueur n'atteint pas le DataStore (jeu existant et jeu neuf).
- **Un joueur qui revient** reçoit une copie neuve et garde son `UserId`.
- **Images, vidéos et fenêtre** montrent le monde du premier joueur présent, sinon celui du serveur.

Pages de Roblox suivies : [client et serveur](https://create.roblox.com/docs/projects/client-server), [arbre du jeu](https://create.roblox.com/docs/projects/data-model), [limites des messages](https://create.roblox.com/docs/scripting/events/remote#argument-limitations), [propriété réseau](https://create.roblox.com/docs/physics/network-ownership), [PlayerGui](https://create.roblox.com/docs/reference/engine/classes/PlayerGui), [sauvegardes](https://create.roblox.com/docs/cloud-services/data-stores).

Comment : un objet a une seule table de données tant que personne ne s'écarte. Le premier changement d'un joueur lui en donne une copie (`own` dans `existing_world.blood`), et `item[1]` rend celle du côté qui agit (`side`).

Coût des corps et de la pleine cadence, en instructions de `studio play --count`, avant puis après, sur les 46 parties du jeu de tous les kits : de 7 à 10 % de moins pour les onze parties de moins de dix secondes, qui ont la même cadence et le même résultat ; jusqu'à 2,5 fois plus pour une partie de 80 secondes, qui joue maintenant toutes ses images.

Coût des pieds, en instructions du simulateur, avant puis après, sur 14 jeux et toutes leurs parties : 0,2 à 0,5 % de plus quand personne ne tombe et que la partie ne touche rien de nouveau (`zones/Pad`, `sauvegarde`, `pets`) ; un joueur arrive sur un sol déjà connu, et rien n'est cherché. Une chute coûte le déplacement de ses seize pièces à chaque image : 48 % de plus dans la partie qui tombe sans cesse (`zones/Visit`). Chaque objet touché pour la première fois est regardé une fois, pour dire s'il est hors d'atteinte. En échange, une pièce à laquelle rien n'est accroché ne cherche plus qui la suit : 28 % de moins sur `DernierPhare`, et 13 % de moins sur les 14 ensemble.

Parties de 60 secondes, `studio play` entier, avant puis après la séparation (4 cœurs) :

| Jeu | 1 joueur | 2 joueurs | 8 joueurs |
| --- | --- | --- | --- |
| Tous les kits | 0,18 s 19 Mio → 0,18 s 19 Mio | 0,22 s 21 Mio → 0,23 s 22 Mio | 0,54 s 37 Mio → 0,62 s 44 Mio |
| 14 000 blocs, chaque joueur en repeint 200 et en crée 20 par seconde | 0,12 s 29 Mio → 0,16 s 35 Mio | 0,14 s 36 Mio → 0,19 s 40 Mio | 0,25 s 57 Mio → 0,37 s 61 Mio |

## Un jeu existant

```blood
let program = sim.existing(items)             // l'arbre complet, voir Item
let source = sim.finish(program, "", steps, stop)
// Exécuter bloodstudio-luau avec source, puis lire sa sortie d'erreur :
let result = sim.read_log(printed)
```

- **Script illisible.** Luau refuse alors tout le programme. Tant que `sim.repair(source, printed)` rend un programme, le jouer à la place : seul le script fautif s'arrête, avec son fichier et sa ligne.
- **Erreur.** `@error ServerScriptService/Main:12: SubtractAsync is not a member of Part "Door" in the simulator`. Les autres scripts continuent. `errors` les compte.
- **Numéros des blocs.** Un bloc du jeu garde le numéro de son `Item`. Un bloc créé pendant la partie reçoit un numéro plus grand que tous les autres. Seuls les blocs changés sont envoyés, 2048 au plus.
- **Trop gros.** Au-delà de 1984 Kio, scripts et objets compris, le résultat est une erreur qui donne la taille et les plus gros scripts. Repère : 14 000 blocs tournés et 10 gros scripts passent.

`network` ne prend pas de temps et peut s'écrire avant `join`. `lose`, `miss` et `repeat` ne touchent que les messages (`RemoteEvent`, `RemoteFunction`) ; `slow` aussi les objets, voir « Fidélité ». Roblox ne perd ni ne répète un `RemoteEvent` : ces lignes servent à éprouver une double demande ou un joueur qui recommence. Un appel perdu n'a jamais de réponse. Ce qui est en route quand le joueur part est perdu.

Simulé : scripts de tous les services habituels, `RunContext`, `Disabled`, modules par position, `_G` et `shared` séparés entre serveur et joueurs, variables globales propres à chaque script, réapparition, outils, équipes, tweens, tags, attributs, rayons, DataStore en mémoire, achats, badges, JSON, clavier.

Comme un serveur et un joueur de Roblox, une partie fait 60 images par seconde : `Heartbeat`, `RenderStepped`, `task.wait()`, `Tween`. Une boucle fait un tour par image jusqu'à la fin, dans `studio play` comme dans `studio replay` : une course y dure autant.

Une boucle qui attend est honnête, aussi longue que soit la partie. Ce qui est compté, c'est combien de tours elle demande par seconde de jeu : 300 000 tours d'avance, puis 3 000 de plus à chaque seconde, soit cinquante boucles à chaque image. Au-delà, les boucles commencées depuis plus de dix secondes ralentissent, le temps que le jeu rattrape, et la partie le dit une fois avec le script qui en a le plus. Quarante boucles à dix tours par seconde gardent leur cadence pendant cinq minutes (`body_tests.blood`). Seule une partie de plus de onze minutes reçoit moins à la seconde : deux millions de tours en tout, car `studio play` s'arrête après trente secondes de processeur. Une heure de jeu du kit `evenements` en prend quinze.

### L'ordre dans une image

Celui de [la liste de Roblox](https://create.roblox.com/docs/scripting/events/deferred#resumption-points) : ce qui arrive (actions de la partie, messages), `PreRender` et `RenderStepped`, `wait` et `delay`, `PreAnimation`, `Stepped`, `PreSimulation`, `PostSimulation`, puis `task.wait` et `task.delay`, puis `Heartbeat`. Un script qui attend ne se réveille que sur une image : la première où son temps est fini.

Un joueur peut avoir un écran à 30, 120, 144 ou 240 : la ligne `images 144` joue les scripts des joueurs à cette cadence. Le serveur reste à 60, comme [celui de Roblox](https://create.roblox.com/docs/performance-optimization/identify#server-compute) : regarder ou filmer ne change rien pour lui. `sim.paced(programme, 144)` fait la même chose sans toucher aux fichiers. Cette ligne ne vaut que pour `studio play` ; ailleurs, un avertissement le dit.

### Les `Tween`

- **Le dernier l'emporte.** Deux `Tween` sur la même propriété : le premier s'arrête avec `Completed(Cancelled)`, toutes ses propriétés comprises. Deux propriétés différentes continuent ensemble. Chaque ordinateur a les siens.
- `Play` pendant la marche ne fait rien. `Pause` garde l'avancement, `Cancel` non. `TweenPosition` et `TweenSize` ne prennent la place d'un autre qu'avec `override`.
- Supposé, la documentation ne le dit pas : un `Tween` avance au début de l'image ; celui qui attend son `DelayTime` n'annule rien avant de partir, et part de la valeur de ce moment ; l'attente ne se répète pas à chaque tour ; au retour de `Reverses`, la courbe est la même qu'à l'aller.
- `SmoothDamp` suit la formule habituelle du ressort amorti, sans `CFrame` : la page de Roblox ne donne pas la sienne.

### Ce qui arrête un script, comme sur Roblox

- **Un nom mal écrit** : propriété, méthode, classe, service, énumération. `Colour is not a member of Part "Door", did you mean Color?` Les noms viennent de la [référence de Roblox](https://create.roblox.com/docs/reference/engine) (`existing_names.blood`). Un nom que Roblox a et que le simulateur ne joue pas s'écrit sans erreur ; le lire sans l'avoir écrit donne `… in the simulator`.
- **Une valeur du mauvais type** dans `Color3.new`, `Color3.fromRGB`, `UDim.new`, `UDim2`, `Vector2.new`, `NumberSequence`, `ColorSequence` : `Color3.new needs a number, got string`. Rien vaut 0, et `"12"` vaut 12. Ce que Roblox répond à un mot n'est pas écrit dans sa documentation : supposé, comme Lune.
- **Les [limites des sauvegardes](https://create.roblox.com/docs/cloud-services/data-stores/error-codes-and-limits)** : 4 194 304 caractères par valeur, 50 par nom, 60 + 40 × joueurs demandes par minute (écritures triées : 30 + 5 × joueurs), 4 Mio écrits et 25 Mio lus par clé et par minute. Au-delà du nombre, une demande attend ; la 31e qui attend est refusée. `GetRequestBudgetForRequestType` dit ce qui reste.
- **Les [limites des messages](https://create.roblox.com/docs/scripting/events/remote#throttling-and-size-limits)** : 500 par seconde et par joueur vers le serveur ; les suivants arrivent plus tard, ou jamais pour un `UnreliableRemoteEvent`. Celui-ci perd aussi un message de plus de 1000 octets (taille estimée) et ce que personne n'écoute. Roblox ne donne pas de taille limite pour un `RemoteEvent` : rien n'est refusé ici.

### Ce qui tombe

Une pièce du Workspace sans `Anchored` tombe à `Workspace.Gravity`, se pose, glisse, bascule, roule si c'est une boule, et s'endort. Jeu existant seulement. Les programmes : `existing_solids.blood` (contacts et calcul) et `existing_physics.blood` (lien avec les pièces).

- **Pousser.** `AssemblyLinearVelocity`, `AssemblyAngularVelocity`, `ApplyImpulse`, `ApplyImpulseAtPosition`, `ApplyAngularImpulse`. Un joueur ne pousse que ce que `SetNetworkOwner` lui a donné, ce qu'il a créé, et la voiture où il s'est assis le premier.
- **Toucher.** `Touched` et `TouchEnded` au contact, `CanCollide` ou non, dès qu'une des deux pièces est libre. Contre un personnage, c'est comme s'il marchait dessus : son `Humanoid` l'entend, et il prend l'outil dont c'est la poignée.
- **Aller vite.** Un projectile ne traverse pas un mur, et touche ce qu'il a traversé entre deux images.
- **Souder.** `WeldConstraint`, `Weld`, `Motor6D` et les autres joints font un seul corps. Une pièce ancrée tient tout le corps. Changer `CFrame` emmène les pièces jointes, ancrées ou non ([page de `CFrame`](https://create.roblox.com/docs/reference/engine/classes/BasePart#CFrame)) ; changer `Position` ne les emmène pas avec un `WeldConstraint`. Voir « Les corps ».
- **Porter.** Un ascenseur déplacé par un `Tween` soulève ce qui est posé dessus. Une pièce ancrée qui a une vitesse est un tapis roulant.
- **Filtrer.** `PhysicsService:CollisionGroupSetCollidable`, `NoCollisionConstraint`.
- **Perdre.** Sous `FallenPartsDestroyHeight`, la pièce est retirée, et son `Model` s'il est vide.
- Masse, frottement et rebond viennent du [tableau des matières](https://create.roblox.com/docs/parts/materials#default-physical-properties) ou de `CustomPhysicalProperties`. Comme dans Roblox, `GetPropertyChangedSignal("CFrame")` ne dit rien d'une chute.

**Un jeu écrit à la main sans `Anchored`** voit maintenant ses pièces tomber, comme dans Roblox. C'était le cas de quatre jeux d'essai. `tests/sim/games/Obby` et `Tycoon`, et `tests/sim/worlds/Storm` : leurs pièces sont maintenant ancrées. `tests/sim/worlds/Body` : il n'a plus de gravité, car son ballon doit être libre pour avoir un propriétaire. Aucun jeu de `games/`, `kits/tests`, `tests/game`, `tests/robot` ou des deux dossiers `tests/pieges` n'a changé de résultat ; une seule pièce y tombe, `Gate` dans `kits/tests/langues`, sans effet sur ses parties.

Témoin : [bbox3d](https://github.com/Joseluk/bbox3d) 0.2.4 (`16ed1bce`, MIT), tout en Blood, sur les 22 scènes de `tests/sim/chute/scenes.txt`, avec les écarts écrits avant la mesure. 19 scènes sont dans l'écart permis. Les trois autres :

| Scène | Écart permis | Mesuré | Pourquoi |
| --- | --- | --- | --- |
| `haut`, une boîte à plat tombe de 50 studs | 0,05 stud | 0,36 | bbox3d part de côté ; la bonne réponse est 0, et le simulateur la donne |
| `rebond`, la même rebondit | 0,3 stud, 2° | 0,36, 6° | la même chose |
| `projectile`, 300 studs par seconde contre un mur | 0,5 stud | 1,02 | les deux s'arrêtent au mur, puis roulent autrement |

Coût. Un jeu sans pièce libre ne paie que la lecture du programme : 1 à 8 % de temps en plus, sur les 40 jeux et kits essayés. Pour compenser, une partie ne charge plus l'interface de la fenêtre (`sim.finish`). `kits/tests/langues`, dont la porte tombe, prend 11 % de plus : 4 millisecondes par partie. Une partie entière s'arrête de faire bouger les pièces après environ dix secondes de calcul, avec un avertissement (quarante caisses relancées sans arrêt : deux minutes et demie de jeu).

**Un tas.** Des blocs libres créés à chaque image finissaient par « Luau: time limit exceeded », alors que `--count` ne disait que 310 instructions : il compte le jeu, pas le simulateur. Deux causes. Un tas se réveillait en entier pour chaque bloc qui tombait dessus ; et la limite de dix secondes en laissait passer vingt-cinq. Maintenant, dans un tas de plus de douze pièces, chacune dort seule ; seule se réveille celle qui est frappée fort, ou qui a perdu son appui. 200 blocs au sol et un de plus toutes les 0,4 s, huit secondes de jeu : 20,7 s de calcul avant, 3,6 s après. Un bloc de plus par image au même endroit, 22 secondes de jeu : 26 s avant, 10,7 s après, et la partie dit à quelle seconde elle a cessé de les faire bouger. Supposé : aucune page ne dit comment Roblox réveille un tas.

| Pièces en piles de dix, deux secondes | Simulateur | bbox3d seul |
| --- | --- | --- |
| 100 | 0,2 s | 0,006 s |
| 300 | 0,6 s | 0,019 s |
| 1000 | 2,0 s | 0,052 s |

**Pourquoi pas bbox3d à côté d'une partie ouverte.** Par image, en millisecondes, mesuré avec `--live` :

| Pièces éveillées | Ici, tout compris | Avec bbox3d : lire les ordres + placer et envoyer les pièces + calcul |
| --- | --- | --- |
| 20 | 0,42 | 0,08 + 0,15 + 0,01 = 0,24 |
| 100 | 2,0 | 0,32 + 0,58 + 0,04 = 0,94 |
| 300 | 6,2 | 0,94 + 1,73 + 0,13 = 2,8 |

Deux fois plus vite au mieux, car c'est le transport qui coûte, pas le calcul. Il faudrait deux échanges par image, au milieu de l'image, pour que `Touched` arrive à sa place, et un second programme pour `studio play` et le robot. Une image dure 16,7 ms : à revoir si un vrai jeu garde plus de 600 pièces éveillées.

### Les corps

Chaque règle a son petit jeu dans `body_tests.blood`.

- **Ce qui est soudé à un personnage** prend sa place et suit : chapeau, tenue, aile tenue par un `Motor6D`. Un modèle entre dans le monde morceau par morceau : ses joints prennent leur place une fois qu'il est là en entier. Une pièce ancrée attire le personnage qu'on lui soude ; un personnage attire ce qui est libre. Quand `C0`, `C1` ou `Transform` change, [la pièce principale reste](https://create.roblox.com/docs/reference/engine/classes/Weld).
- **Un outil équipé** est [dans la main droite, par son `Handle`](https://create.roblox.com/docs/players/tools#set-the-handle), placé par `Grip`, et ses autres morceaux avec lui. Pas confirmé : le nom du joint (`RightGrip`) et sa place dans la main.
- **Ce qu'un joueur soude seul** à un personnage ou à une pièce du serveur suit dans son monde à lui.
- **Un personnage tenu par une pièce ancrée** est [ancré avec elle](https://create.roblox.com/docs/physics/assemblies#anchoring-behavior), et [le serveur possède ce qui est ancré](https://create.roblox.com/docs/physics/network-ownership) : son joueur ne le déplace plus que chez lui. Poser le conducteur ailleurs emmène le véhicule.
- **Un sol qui porte.** Une pièce ancrée qui a une vitesse (`AssemblyLinearVelocity`, `AssemblyAngularVelocity`) [emmène qui la touche](https://create.roblox.com/docs/reference/engine/classes/BasePart#Velocity) ; une pièce libre aussi. Un sol qui monte ou descend emmène qui est dessus, un mur qui avance le pousse, un autre mur l'arrête.
- **Pas confirmé**, aucune page ne le dit : un sol ancré qu'un script ou un `Tween` déplace sans lui donner de vitesse glisse sous les pieds ; qui est sur un sol qui tourne ne tourne pas lui-même ; un contact par `CFrame` n'envoie pas `Touched` au personnage.
- **Un bloc de carte tourné**, ou d'une autre forme : les quatre dernières valeurs de sa ligne `__part` (RY, RX, RZ en degrés, numéro de `PartType`). Le script lit `CFrame`, `Orientation` et `Shape` ; les rayons touchent la vraie forme : bloc, boule, cylindre, coin, coin d'angle.
- **Marcher sur une pente.** `Humanoid:MoveTo` suit le sol image par image quand quelque chose de solide et de non plat est sur le chemin : rampe, piste penchée, coin. Au-delà de [`MaxSlopeAngle`](https://create.roblox.com/docs/reference/engine/classes/Humanoid#MaxSlopeAngle) (89 par défaut, 0 à 89), le personnage est arrêté, ou glisse s'il y est déjà. Un mur qui penche plus l'arrête. Sans rien de penché sur le chemin, `MoveTo` arrive à son heure tout droit, comme avant. Pas confirmé : `WalkSpeed` est comptée le long de la pente et vaut aussi pour la glissade ; une marche de 1,2 stud est montée. Changer `MaxSlopeAngle` sous un personnage arrêté ne le fait glisser qu'à son prochain pas.
- Dans la fenêtre, c'est elle qui déplace le personnage de son joueur : le simulateur le laisse dès son premier `at`.

### Le sol lisse

Jeu existant, et jeu neuf qui a une fiche dans `terrain/` : `existing_ground.blood`, une épreuve par règle dans `ground_tests.blood`. Ce qui marche et ce qui manque : le tableau de [`studio/terrain`](../terrain/README.md#dans-un-jeu).

- **Un seul sol, plusieurs vues.** Le serveur a les cubes ; un joueur qui en change un garde sa copie des morceaux changés, et ce que le serveur écrit y arrive quand même.
- **Un morceau de 32 × 32 × 32 cubes n'est ouvert que si un pied ou un rayon y va.** La place passe telle quelle dans le programme, ligne `__land`.
- **Nager.** Dans l'eau profonde, le milieu du corps reste à la surface ; `Swimming`, `FloorMaterial` vaut `Water`. `MoveTo` vers un point à plus de 3 studs sous la surface plonge. Supposé : laissé sous l'eau, il remonte seul, à la vitesse de qui nage.
- **Remplir sous quelqu'un** le soulève ; creuser le fait tomber.
- **Copier.** `CopyRegion` garde un morceau, `PasteRegion` le remet là ou ailleurs ; toute la carte (`MaxExtents`) se remet en comparant les blocs, sans récrire ceux qui n'ont pas changé. Supposé : le `Max` de la région est compris.
- **Pour qui dessine**, la ligne `soil` de [`docs/PLAY.md`](../../docs/PLAY.md) dit les cubes changés, et eux seuls.

Coût, en instructions du simulateur (`studio play --count`), sur un sol plat de 512 studs :

| | Sur un bloc | Sur le sol lisse |
| --- | --- | --- |
| Lire le jeu et attendre 12 s, un joueur debout | 10 500 | 116 000 |
| Marcher 100 studs (`MoveTo`, 380 images) | 10 600 | 9 600 000, soit 25 000 par image |
| Un `Raycast` vers le bas | moins de 100 | 2 700 |
| Un `Raycast` à plat de 100 studs au ras du sol | | 43 000 |
| `FillBall` de rayon 10 | | 45 000 |
| `ReadVoxels` de 16 × 16 × 16 | | 680 000 |

Un jeu sans sol ne paie qu'une question par rayon.

### Les pieds

Jeu existant seulement : `existing_bodies.blood`, une épreuve par règle dans `feet_tests.blood`. Un corps debout ne coûte rien : il n'est regardé que s'il a bougé, ou si la pièce sous ses pieds a changé.

- **Tomber.** Sans sol, un personnage descend à [`Workspace.Gravity`](https://create.roblox.com/docs/reference/engine/classes/Workspace#Gravity), atterrit, et touche ce qu'il traverse et le sol où il arrive. Sous [`FallenPartsDestroyHeight`](https://create.roblox.com/docs/reference/engine/classes/Workspace#FallenPartsDestroyHeight), il meurt.
- **Le dire.** [`StateChanged`](https://create.roblox.com/docs/reference/engine/classes/Humanoid#StateChanged) : `Freefall`, `Landed`, `Running` ; [`FreeFalling`](https://create.roblox.com/docs/reference/engine/classes/Humanoid#FreeFalling) vrai puis faux ; [`FloorMaterial`](https://create.roblox.com/docs/reference/engine/classes/Humanoid#FloorMaterial) : la matière du sol, `Air` sans sol. Les scripts du serveur et de tous les joueurs l'entendent.
- **Être lancé.** [`AssemblyLinearVelocity`](https://create.roblox.com/docs/reference/engine/classes/BasePart#AssemblyLinearVelocity) et [`ApplyImpulse`](https://create.roblox.com/docs/reference/engine/classes/BasePart#ApplyImpulse) sur n'importe quel membre ; [`LinearVelocity`](https://create.roblox.com/docs/reference/engine/classes/LinearVelocity) (`Vector`, `Line` et `Plane`, avec sa force) et [`BodyVelocity`](https://create.roblox.com/docs/reference/engine/classes/BodyVelocity) tant qu'ils sont là. Un mur et un plafond arrêtent.
- **Sauter.** [`Humanoid.Jump`](https://create.roblox.com/docs/reference/engine/classes/Humanoid#Jump), `ChangeState(Jumping)` et la touche `Space` que le jeu n'a pas prise, avec `JumpPower` ou `JumpHeight`.
- **S'asseoir.** Toucher un [`Seat`](https://create.roblox.com/docs/reference/engine/classes/Seat) ou un [`VehicleSeat`](https://create.roblox.com/docs/reference/engine/classes/VehicleSeat), ou `seat:Sit(human)`, crée `SeatWeld` et donne `Occupant`, `SeatPart`, `Sit`, `Seated`. Sauter, `Sit = false`, détruire le `SeatWeld` ou mourir le défait.
- **Sans joueur.** Un modèle qui a un `Humanoid` et un `HumanoidRootPart` libre est porté, poussé, et tombe quand son sol s'en va ou quand on le lance. Posé en l'air par un script, il y reste : beaucoup de jeux placent leurs monstres eux-mêmes.

**Ce que ça coûte.** Une chute que personne ne regarde est calculée d'un coup, et les membres ne prennent leur place que quand quelqu'un les lit ; les sommes sont les mêmes, dans le même ordre. En instructions (`play --count`), face au simulateur d'avant les pieds : `zones/Visit` +4,7 % (Ana y tombe vraiment dans le vide, meurt et revient), `obby/Back` +2,6 %, `recolte/Tools` −1,1 %.

**Posé en l'air : la règle.** Une partie (`go`, `touch`) ou un script peut poser un corps au-dessus du sol. S'il y a un sol quelque part dessous, il y tombe. S'il n'y a rien dessous, il reste où on l'a posé, comme avant : une petite partie d'essai n'a souvent pas de sol. Il ne tombe dans le vide que s'il perd le sol qu'il avait, le quitte en marchant, ou est lancé. Un corps dont le sol est à moins de 1,2 stud sous les pieds est debout, et n'est pas descendu.

Sur 987 parties écrites avant (jeux, kits et leurs épreuves), 20 changent, et aucune dans `games/` :

| Parties | Ce qui change |
| --- | --- |
| `creuser` (4, et celle du kit) | on tombe dans le trou qu'on creuse |
| `ennemis/Dedale1` à `4`, `evenements/Gifts` | ce qui portait le joueur disparaît au-dessus du vide : il meurt |
| `ennemis/FouleLoin`, `manches/Last` | un compte ou une ligne d'écran, décalés d'une image |
| `attaques` (3), `boss` (3), `obby/Tower`, `manches/Cheat` | elles comptaient sur un corps qui flotte : un sol, un mur ou le mot `fly` ont été ajoutés |

Les pages citées dans cette partie sont celles où la règle est écrite ; le site de Roblox était fermé à la machine qui a fait ce travail : elles n'ont pas été relues mot à mot, et rien n'a été comparé avec le vrai Roblox.

**Supposé**, à notre connaissance aucune page ne le dit : 1,2 stud pour une marche ; un corps tient dès que son milieu, ou un point à 0,8 stud, est au-dessus d'un sol ; en l'air, il garde sa vitesse à plat ; au sol, il la perd comme un bloc qui frotte de tout son poids ; une vitesse à plat qui ne dépasse pas `WalkSpeed` est celle d'une marche, et ne déplace rien ; une poussée de moins de 5 studs par seconde ne décolle pas ; assis, le milieu du corps est à un demi-stud et une demi-hauteur au-dessus du siège ; on ne se rassoit pas avant trois secondes sur le siège qu'on quitte.

**Dans la fenêtre**, c'est elle qui fait marcher, sauter et tomber le personnage de son joueur (`at`). Le simulateur en déduit sa vitesse, `FloorMaterial` et les états du `Humanoid`, et lui dit quand un script le lance (`throw`) ou l'assoit (`walk … 0`). Espace fait sortir du siège.

**Un siège sur une pièce libre** tombe et roule avec elle et avec qui est assis : ils font [un seul corps](https://create.roblox.com/docs/physics/assemblies), dont le poids compte.

**Pas encore** : un personnage debout sur une pièce libre ne pèse pas sur elle. Des moteurs, seuls `LinearVelocity` et `BodyVelocity` le poussent ; les autres le disent. Le terrain ne porte personne : dans un jeu qui en a un, personne ne tombe dans le vide.

### Les liaisons

Jeu existant seulement : `existing_joints.blood`, une épreuve par règle dans `joints_tests.blood`. Un jeu sans liaison ne paie rien.

| Ce qui lie deux pièces | Ce qui est joué |
| --- | --- |
| [`HingeConstraint`](https://create.roblox.com/docs/physics/constraints/hinge) | `Motor`, `Servo`, limites, `CurrentAngle` |
| [`PrismaticConstraint`](https://create.roblox.com/docs/physics/constraints/prismatic), `CylindricalConstraint`, `SlidingBallConstraint` | `Motor`, `Servo`, limites, `CurrentPosition` |
| [`RopeConstraint`](https://create.roblox.com/docs/physics/constraints/rope), `RodConstraint`, [`SpringConstraint`](https://create.roblox.com/docs/physics/constraints/spring) | longueur, raideur, amortissement, limites du ressort |
| `BallSocketConstraint`, `RigidConstraint`, vieille charnière `Rotate` | l'angle limite de la rotule |

| Ce qui pousse une pièce | Ce qui est joué |
| --- | --- |
| [`LinearVelocity`](https://create.roblox.com/docs/reference/engine/classes/LinearVelocity), `AngularVelocity` | `Vector`, `Line`, `Plane`, leurs forces, `RelativeTo` |
| [`AlignPosition`](https://create.roblox.com/docs/physics/constraints/align-position), `AlignOrientation` | un ou deux points, vitesse et force limites, `RigidityEnabled`, réaction |
| `VectorForce`, `Torque`, `BodyForce`, `BodyThrust`, `BodyVelocity`, `BodyAngularVelocity`, `BodyPosition`, `BodyGyro` | leur force ou leur but |

**Conduire.** `W`, `S`, `A`, `D` et les flèches donnent `Throttle`, `Steer`, `ThrottleFloat` et `SteerFloat` au [`VehicleSeat`](https://create.roblox.com/docs/reference/engine/classes/VehicleSeat) où le joueur est assis ; `key Ana W 3` tient la touche trois secondes. Le siège n'entraîne lui-même que les vieilles charnières (`Rotate`) tenues à ce qui est soudé à lui : c'est ce que dit sa page. Avec des `HingeConstraint`, un script lit `ThrottleFloat`, comme dans Roblox. Un siège que rien n'entraîne le dit après une seconde de gaz.

**À qui est la voiture.** Au joueur nommé par `SetNetworkOwner`, sinon au [premier assis](https://create.roblox.com/docs/physics/network-ownership), pour tout ce que des liaisons tiennent sans pièce ancrée. Ce que son `LocalScript` écrit dans un moteur compte alors, sans passer par le serveur.

**Supposé**, à notre connaissance aucune page ne le dit : pour le siège, `MaxSpeed` est la vitesse du bord de la roue, `Torque` ce qu'elle gagne par seconde, `TurnSpeed` des radians par seconde, un côté plus vite que l'autre ; la vitesse d'un `Servo` ou d'un `Align…` est le chemin qui reste fois `Responsiveness`, sans dépasser le but ; `LinearVelocity` pousse le centre du corps ; `BodyPosition` et `BodyGyro` sont un ressort de raideur `P` et d'amortissement `D` ; `RigidConstraint` est une liaison très raide, pas un seul corps ; `AlignPosition.MaxVelocity`, `AlignOrientation.MaxAngularVelocity` et `SpringConstraint.MaxForce` n'ont pas de limite tant qu'on ne leur en donne pas.

**Dit au joueur de la partie, et pas joué** : `UniversalConstraint`, `TorsionSpringConstraint`, `LineForce`, `Plane`, `RocketPropulsion` (la pièce reste où elle est) ; `Restitution` des limites, `WinchEnabled`, `TwistLimitsEnabled`, `SoftlockServoUponReachingTarget`, les limites d'angle d'un `RodConstraint` (la liaison marche sans). De même l'événement `ReachedTarget` et le `P` de `BodyVelocity`.

**Une petite pièce entre deux lourdes**, comme le moyeu d'une roue, compte pour un trentième de ce qu'elle tient : sans cela, la liaison plie. Les scripts lisent toujours sa vraie masse.

**Une roue roule.** Un `Cylinder` touche par une ligne, et non par des coins. Une `MeshPart` ou une `Union` compte comme sa boîte, sauf si elle tourne sur une charnière autour d'un axe où elle est aussi large que haute : elle compte alors comme un cylindre (supposé).

**Marcher dans une porte** tenue par une charnière la pousse. Ce qu'un moteur entraîne (porte, voiture, ascenseur) écarte qui est sur son chemin.

### Ce qu'un jeu reçu montre

`received_tests.blood` écrit trois places comme Roblox les enregistre (`.rbxlx`), les importe et les joue avec les vrais programmes : une voiture sur ressorts, un ascenseur et un radeau, deux portes. Rien ne vient d'un vrai jeu. Ce qu'elles ont fait trouver et corriger : une roue `Cylinder` était carrée ; la densité et le frottement écrits dans le fichier (`CustomPhysicalProperties`) n'étaient pas lus ; une porte à moteur s'arrêtait sur un personnage, et un personnage traversait une porte libre ; un moyeu léger pliait sous la voiture ; `InclinationAngle` n'était pas joué.

Encore faux. La partie le dit une fois, quand le jeu s'en sert :

- Une `MeshPart` qui n'est pas une roue compte comme sa boîte, quel que soit `CollisionFidelity` : une arche est pleine, un toit est plat.
- Un personnage debout ne pèse pas : une planche sur un axe ne penche pas sous lui, une voiture ne s'enfonce pas.
- `MoveTo` pousse ce qu'une liaison tient, mais traverse une caisse libre sans la bouger. (`go` et `touch` posent le corps : ils ne poussent rien en chemin, et ce n'est pas dit.)

Pas dit : l'adhérence d'une roue suit le frottement des matières, pas un vrai pneu : une vitesse ou un virage mesuré ici n'est qu'un ordre de grandeur.

### Événements différés

`Workspace.SignalBehavior` est suivi. `Deferred`, le choix des places neuves : [une fonction reliée à un événement tourne après le script qui l'a causé](https://create.roblox.com/docs/scripting/events/deferred). Sans cette propriété, ou avec `Default` : tout de suite, comme Roblox aujourd'hui. `AncestryDeferred` est joué comme `Immediate`. Les jeux de Blood Studio n'écrivent pas encore cette propriété.

### Une position qui n'est pas un nombre

Une position NaN envoie la pièce sous la carte, puis hors du monde ; un personnage meurt et revient. C'est ce que dit [un développeur](https://devforum.roblox.com/t/part-orientation-randomly-resets-on-setting-position/3844747), pas la documentation. L'endroit et le délai exacts sont supposés.

### Fidélité

Chaque point a son petit jeu dans `faithful_tests.blood`.

- **`Workspace.AuthorityMode = Server`** rend les événements différés et allume la simulation fixe, comme [la page de Roblox](https://create.roblox.com/docs/projects/server-authority#setup) le dit. La prédiction des joueurs n'est pas jouée : un avertissement le dit.
- **`RunService:BindToSimulation`** : 60 pas par seconde ou moins (`Enum.StepFrequency`), quel que soit l'écran, la plus petite priorité d'abord. Sans `UseFixedSimulation`, une erreur. Supposé : les pas passent entre `PreSimulation` et `PostSimulation`. Pas encore : l'erreur de Roblox sur une propriété interdite dans un pas. Comme toute boucle, elle ralentit après dix secondes de partie.
- **Un écran créé par un script** avec `ResetOnSpawn` vrai part à la mort du joueur.
- **Une `Camera` du serveur** ne se voit pas chez les joueurs, et ce que le serveur écrit sur `CurrentCamera` non plus. Une caméra rangée dans un `Model` créé par le serveur se voit encore.
- **`network Mia slow 1`** retarde aussi ce que les scripts du serveur changent chez Mia : propriétés, attributs, tags, objets créés, déplacés, détruits, dans l'ordre des messages. Arrivent encore tout de suite : un nouveau nom, une équipe, le corps et les écrans donnés à la réapparition, et ce que Mia commande elle-même.
- **Une boucle sans fin** n'arrête qu'elle-même, après dix à vingt millions de tours sans attendre, avec son script et sa ligne. Les tours sont comptés : même résultat sur toute machine. Coût sur ArenaQuest, deux joueurs et deux minutes : moins de 1 %. Une boucle dont chaque tour est très lourd atteint encore la limite de temps de toute la partie.
- **Le hasard** est à chacun : `math.random`, `Random.new()` et `BrickColor.random()` ont une suite pour le serveur et une par joueur, car [chaque script tourne sur son ordinateur](https://create.roblox.com/docs/projects/client-server). Un son choisi au hasard chez un joueur ne change plus la vie des adversaires. Sept des 987 parties en changent un détail, aucune ne rate.
- **Un décalage d'`UDim`** est entier. Roblox ne dit pas comment il coupe : vers zéro, comme Lune.
- **`view NOM`**, pour une partie ouverte : l'écran et le monde de ce joueur. Dès le premier `view`, `own ID` dit un objet que ce joueur a seul, `boardof ID NOM` à qui est un panneau.

### La carte qui arrive par morceaux

Quand la place a `StreamingEnabled`, un joueur n'a pas encore ce qui est loin. Le serveur, lui, a tout. Dans une partie, `streaming yes`, `streaming no` ou `streaming yes 64 256` avant le premier `join` décide à la place du jeu. Code : `existing_flow.blood`.

- **Chez un joueur**, une pièce lointaine n'existe pas, ni ce qu'elle contient : chemin, `FindFirstChild`, `GetChildren`, `GetDescendants`, tags, rayons et messages la rendent absente. Dossiers, modèles, scripts et valeurs sont là. Elle arrive quand il approche, avec `ChildAdded`, `DescendantAdded` et le signal de son tag ; `WaitForChild` l'attend.
- **Ce qui vient ensemble** : des pièces soudées, un modèle `Atomic`. `Persistent` est toujours là ; `PersistentPerPlayer` l'est pour qui a reçu `AddPersistentPlayer`, et vaut `Atomic` pour les autres.
- **Demander** : `RequestStreamAroundAsync`, `ReplicationFocus`, `AddReplicationFocus`. `touch` et `use` d'une partie font d'abord venir l'objet.
- **Une erreur** sur un objet pas encore arrivé dit son nom, sa distance et quoi écrire. Sans jouer, `studio check` montre dans `traps` les chemins directs d'un script de joueur vers un objet hors de `StreamingMinRadius` autour du départ.

Non vérifié, choisi ici, car le dépôt n'a que les noms de l'API (`references/api.txt`) et aucun essai dans Roblox. La page [Instance streaming](https://create.roblox.com/docs/workspace/streaming) n'a pas pu être lue : le réseau des agents refuse cet hôte (essayé le 2 janvier 2027). Rien de ce qui suit n'est donc dit conforme :

- le moment : ce qui est dans `StreamingMinRadius` est là tout de suite, ce qui est dans `StreamingTargetRadius` une demi-seconde après, puis à chaque seizième de ce rayon parcouru (32 studs au plus) ;
- avant d'avoir un corps, le joueur est là où il apparaîtra ;
- `StreamOutBehavior` `Default` et `LowMemory` n'enlèvent jamais rien ; `Opportunistic` enlève ce qui dépasse `StreamingTargetRadius` ;
- le sol lisse et les corps des joueurs sont toujours là ; un script rangé dans une pièce lointaine tourne dès le début ;
- `StreamingIntegrityMode` ne fait rien : le jeu ne se met pas en pause ;
- `PersistentLoaded` part aussitôt après l'arrivée du joueur.

Coût, en instructions du moteur, sur une carte de 4 096 studs et 6 000 blocs : 9,5 % de plus pour un joueur qui marche une minute, 12 % pour deux, 12 % pour dix sauts de 200 studs ; sur 1 000 blocs et un jeu qui ne fait rien, 14 %. Au chronomètre, aucune différence visible. Une place sans streaming ne paie rien.

### Ce qui coûte

Mesuré en instructions machine sur trois gros jeux (`DuelDesDocks`, `FlotteDesIles`, une ville), pas au chronomètre. Cinq règles pour changer le moteur sans le ralentir :

- `type` et `math` ne sont jamais réécrits dans le moteur : Luau n'appelle alors aucune fonction pour `math.max` ou `type(x)`. Ce qu'un script doit voir changé (`math.random`, `type`) passe par `__math` et `__type`, donnés seulement au script qui s'en sert.
- `item[1]` appelle une métaméthode sur un objet qu'un joueur a changé seul, dix fois plus cher : `rawget(item, 1)` d'abord, là où l'on passe souvent.
- `realm.linked` compte les objets qui changent de parent ou de nom. `realm.below` et `partsOf` gardent leur liste tant qu'il ne bouge pas : ne jamais écrire dans ces listes.
- Un `Vector3` n'est gelé que si un script peut écrire `.X =`, `.Y =` ou `.Z =` ; un `CFrame` ne l'est jamais, sa métatable refuse l'écriture avec le même message.
- Un rayon ne regarde une case de la grille que là où il la traverse.

Le reste n'est pas dans le moteur : pour une partie courte, lire et compiler le programme fait près d'un tiers du temps.

## Une partie qui reste ouverte

`bloodstudio-luau --live --game` charge le jeu une fois, puis avance pas à pas. Les ordres et les réponses sont dans `docs/PLAY.md`.

```blood
let source = sim.live(program, parts, files)  // files : (chemin dans le jeu, fichier du projet)
```

`STUDIO_PLAY_PROGRAM=SORTIE studio play JEU` écrit ce programme sans jouer les parties de `play/`. `STUDIO_PLAY_PARTS=FICHIER` donne des lignes `__part` à la place du contenu de Workspace.

- **Premier pas.** Il lance les scripts, puis envoie tous les blocs visibles. Les suivants n'envoient que les changements.
- **`part`.** Trois champs suivent TRANSPARENCE : `SOLIDE TANGAGE ROULIS`. SOLIDE vaut 0 ou 1. Les angles sont ceux d'`Orientation`, en degrés.
- **Transparence.** Celle du premier joueur, `LocalTransparencyModifier` compris. Une boule a l'épaisseur de son plus petit côté, un cylindre celle du plus petit de Y et Z.
- **Bloc transparent.** Il est envoyé avec TRANSPARENCE 1 s'il arrête le joueur ou si un script attend son contact. Sinon : `gone`.
- **`at`.** Le centre du HumanoidRootPart, dans les deux sens. Sous `FallenPartsDestroyHeight`, le joueur meurt puis revient. Un joueur mort ne reçoit pas de `at`.
- **`walk NOM VITESSE SAUT LIBRE`.** Comment la fenêtre peut déplacer ce personnage : studs par seconde, vitesse de départ d'un saut, et 0 s'il est mort ou ancré. Envoyé au début, puis à chaque changement.
- **`join`.** La position ne sert qu'à un jeu sans SpawnLocation.
- **`key`.** La touche déclenche aussi le `ProximityPrompt` le plus proche, à portée.
- **`view NOM`** : voir « Fidélité ».
- **`trace`**, avant le premier pas : la caméra et les sons de chaque joueur (`docs/PLAY.md`). Éteint, rien n'en est calculé. Une `Sound` mise à `Playing = true` compte comme `Play`.
- **`leave NOM`** sans ID : le joueur quitte la partie.
- **Messages.** `src/ServerScriptService/Main.server.luau:12: texte`. Pour un fichier `.blood`, « (ligne du Luau produit) » suit la ligne. 100 messages par pas au plus.
- **Temps.** 20 s de calcul pour charger, 10 s pour le premier pas, 3 s pour les autres. Au-delà : `fail`, avec le script et sa ligne.
- **Interface.** Après chaque pas, `__gui()` est appelée si elle existe. Elle répond avec `say(ligne)`, numérote avec `number(item)` et lit `screen`. L'ordre `wheel` appelle `__wheel(joueur, item, crans)`.

## Limites

- Un jeu dans l'ancien Blood n'a pas de physique : rien n'y tombe. Ses `CFrame` n'ont pas de rotation : un bloc de carte tourné y reste droit, le script lit `Orientation` et `Shape`, et un avertissement le dit.
- Ce qu'un personnage ne fait pas encore : « Les pieds ». Arrêté par un mur, il ne glisse pas le long. Un contact entre un joueur et une pièce ancrée est demandé par la partie ou vu par l'éditeur.
- Une pièce est une boîte ou une boule. Un cylindre ne roule pas ; pour une pièce qui tombe, une rampe (`WedgePart`), un maillage et le terrain ne portent pas comme dans Roblox.
- Quelques moteurs et liens ne bougent rien : voir « Les liaisons ». Une `Explosion` ne pousse pas.
- Le serveur calcule toutes les pièces libres. Ce qu'un joueur crée tombe chez lui seul, et ne pousse pas ce que le serveur a.
- Détruire une pièce n'envoie pas `TouchEnded` à ce qu'elle touchait : supposé, la documentation ne le dit pas.
- `StreamingEnabled` : voir « La carte qui arrive par morceaux », et sa liste de ce qui n'est pas vérifié.
- Seuls le personnage et les pièces de `SetNetworkOwner` sont commandés par un joueur. Roblox donne aussi les pièces libres au joueur le plus proche : pas ici.
- Un script du serveur entend encore le clic d'un bouton copié de `StarterGui`, et le voit : supposé, sans comparaison avec Roblox.
- Une fonction Roblox absente arrête le script avec une erreur, pour ne pas cacher le problème.
- 20 secondes de calcul au plus, 24 Mio de source avec `--game` (1 seconde et 2 Mio dans l’éditeur).

Pour un jeu existant :

- Une valeur du mauvais type n'est refusée que pour une propriété que le simulateur joue.
- Un jeu dans l'ancien Blood (sans `//! luau`) n'a ni le contrôle des noms, ni les limites, ni les événements différés.
- `QueryDescendants` ne connaît pas `:in-radius`. `debug.info` donne seulement `s` et `l`, pour un niveau de la pile.
- **La caméra de chaque joueur** est là où Roblox la met, à chaque lecture, même quand aucun script ne l'écrit : derrière le corps, plus près si un mur la gêne, ou dans la tête en première personne. `CFrame`, `Focus`, `ViewportSize`, `WorldToViewportPoint`, `WorldToScreenPoint` (58 points plus haut, sous la barre), `ViewportPointToRay` avec sa profondeur, `ScreenPointToRay`. Ce qu'un script écrit tient jusqu'à l'image suivante ; ensuite Roblox ne garde que la direction du regard. `Scriptable` : tout reste. Une image que personne ne lit ne coûte rien. Une autre caméra a un écran de 1 sur 1, comme la page de Roblox le dit. Relu dans le dépôt `Roblox/creator-docs` (`Camera.yaml`), `create.roblox.com` étant fermé d'ici. Les pages ne donnent pas ces nombres, qui sont **supposés** : 12,5 de distance, 1,5 au-dessus du milieu du corps, 15° vers le bas, tête à moins de 1, regard limité à 80°, mur à 0,3.
- Ce qui manque à cette caméra : `GetPropertyChangedSignal("CFrame")` ne dit que ce qu'un script écrit ; `Watch`, `Fixed` et `Orbital` ne bougent pas ; `Mouse.Hit` ne la suit pas.
- `BindToRenderStep` ignore sa priorité : les fonctions tournent dans l'ordre où elles ont été reliées.
- Un jeu dans l'ancien Blood a la même cadence et le dernier `Tween` l'emporte aussi, mais un `Tween` y saute à sa fin et les tâches passent avant toute l'image.
- Un jeu dans l'ancien Blood : une boucle sans `task.wait` arrête toute la partie, sans nommer le script.
- Un personnage est toujours R15, sauf avec un `StarterCharacter`. `MoveTo` va tout droit et arrive à l'heure prévue, sauf sur une pente (« Les corps »).
- Un rayon voit un maillage comme sa boîte.
- Stop, dans la fenêtre, arrête tout de suite : `BindToClose` n'est pas appelé. Le réseau (`HttpService:GetAsync`) donne une erreur.
- `RunService:IsStudio()` répond vrai.
- Dans `studio play`, `UIListLayout` ne place pas les éléments et l'écran fait 1280 × 720. Une partie ouverte les place, à la taille de la vue.

### L'écran d'une partie ouverte

Ce qui est montré : les `ScreenGui` actifs du `PlayerGui` du premier joueur, placés directement dedans, dans un `Folder` ou dans un autre `ScreenGui` actif. Comme dans Roblox, un élément rangé sous un script, un `Configuration` ou un `UIListLayout` n'est pas dessiné. Un jeu neuf suit les mêmes règles.

**Images.** Le fichier est lu dans `$BLOODSTUDIO_ASSETS/ID`, sinon dans `~/.cache/blood-studio/assets/ID`. Rien n'est téléchargé. Cadre neutre si le fichier est absent, illisible ou de plus de 32 Mio, pour `rbxthumb://` et `rbxasset://`, et au-delà de 256 Mio d'images affichées. Une image de plus de 1024 pixels est réduite. Un fichier ajouté pendant la partie n'est lu qu'à la suivante.

**`BillboardGui` et `SurfaceGui`.** Ceux que voit le premier joueur : dans Workspace, ou dans PlayerGui avec un `Adornee`, y compris sur une pièce clonée, un `Attachment`, un `Model` ou un personnage. Le simulateur dit où ils sont ; leur contenu n'est calculé que pour la taille vue (`canvas ID L H`). 200 écrans : 9 ms quand tous changent de taille, 0,1 ms sans changement. Un bouton répond au clic si rien n'est devant lui. La molette y fait défiler une liste, et le bouton sous le pointeur est marqué. Pas encore : `SurfaceGui` courbé, `ZIndexBehavior` entre deux écrans.

Pas dessiné :

- L'écran du deuxième joueur, sans l'ordre `view`.
- `BillboardGui` et `SurfaceGui` dans le rendu rapide (boîtes).
- Le contenu de `ViewportFrame` et `VideoFrame` : cadre neutre.
- `Rotation`, `HoverImage`, `PressedImage`.

Différent de Roblox :

- Polices : toutes en Inter, la largeur des textes change donc un peu. `LineHeight` est ignoré. Un texte riche perd ses styles.
- `UIGradient` : une seule couleur, la moyenne du dégradé.
- Coins : le même rayon aux quatre coins.
- Placement : `UITableLayout`, `UIFlexItem` et `ItemLineAlignment` sont ignorés, comme une disposition placée dans un `Folder` et une taille négative.
- La barre du haut fait 58 pixels. `ScreenInsets` est approché.
- Souris : `MouseEnter` et `MouseLeave` ne sont pas envoyés. Un appui qui bouge de plus de 4 pixels tourne la caméra. La molette sur un élément visible ne zoome pas.
- On ne peut pas écrire dans un `TextBox`.

Supposé, sans comparaison avec Roblox : un `UIScale` placé dans un `ScreenGui` ne change que les décalages, la dernière ligne d'une grille s'aligne seule, et deux écrans de même `DisplayOrder` suivent l'ordre de l'arbre.

Une partie réussie ici doit encore être essayée une fois dans Roblox Studio avant publication.

Tests : `cd studio && blood test sim` pour un monde par joueur (jeux de `tests/sim/worlds`, joués par le vrai `build/studio`) et pour chaque écart avec Roblox (`gaps_tests.blood`, `motion_tests.blood`, `fall_tests.blood`, `body_tests.blood`, `feet_tests.blood` et `faithful_tests.blood`, un petit jeu et la page qui donne la réponse), `build/studio proof sim` pour les parties, `bash tests/studio_play_gui.sh` pour l'écran. Les jeux de `tests/sim` sont écrits pour ces tests.
