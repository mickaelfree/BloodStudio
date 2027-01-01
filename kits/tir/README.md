# Kit `tir`

Un jeu de tir complet dans une arène : cinq armes, trois sortes de parties, et des adversaires quand on est seul.

Par défaut on entre par un bloc `Tir_Entree` ou par l'écran `Arena` : le reste du jeu ne change pas. `Auto: true` dans `TirSettings` : tout le jeu est l'arène.

## La carte

| Bloc | Rôle |
| --- | --- |
| `Tir_Depart` | une place de départ, le dessus est le sol ; une dizaine, loin les unes des autres |
| `Tir_Zone` | la zone à tenir ; sans elle, cette partie est sautée |
| `Tir_Repere` | un coin par où passent les adversaires ; invisible en jeu |
| `Tir_Entree` | la porte |

`maps/Tir.scene` est un exemple, à déplacer ou à remplacer. Les adversaires marchent en ligne droite d'un bloc à l'autre : mettre un `Tir_Repere` à chaque tournant.

## Les commandes

| | Clavier et souris | Manette | Doigt |
| --- | --- | --- | --- |
| Tirer, viser | boutons gauche et droit | gâchettes | deux boutons à droite ; le doigt qui tire tourne aussi la vue |
| Recharger | R | X | R |
| Changer d'arme | 1 à 5, E, Q, molette | L1, R1 | toucher l'arme ; un téléphone en montre trois, celle en main au milieu |
| Vue | V | stick droit | dans l'écran |
| Écran | P | croix, haut | son bouton |

L'écran se range seul : hors du joystick et du saut avec des doigts, armes plus larges sur un grand écran, croix au vrai milieu de l'image. Sur un téléphone, le bandeau du kit `tutoriel` monte dans la barre de Roblox pour ne pas la couvrir. Un style (`studio theme`) peut redessiner les fenêtres, même sans leur titre.

Dans l'arène, ces touches ne font rien d'autre, même si un autre kit s'en sert.

| Arme | Idée | Vie enlevée (sur 100) |
| --- | --- | --- |
| Needle | précise, une lunette ; large sans viser | 60, le double à la tête |
| Hive | rapide, s'ouvre quand on garde le doigt | 11, onze fois par seconde |
| Fan | neuf plombs, rien après 45 studs | 90 de tout près |
| Comet | lente, explose ; on la voit venir | 95, moins au bord |
| Skipper | un disque qui rebondit trois fois | 30, et 12 de plus par mur |

## Le serveur décide

Un joueur dit seulement : je tire, d'ici, par là, et j'ai vu cet instant. Le serveur refuse un tir trop rapide, sans balle, avec une autre arme que la sienne, ou dont l'œil est à plus de `Loose` studs (4) de sa tête ou derrière un mur. Il tire lui-même la dispersion : un client changé ne la connaît pas.

Il remet à sa place un corps qui va trop vite, qui court en visant, qui traverse un mur ou qui reste en l'air plus d'une seconde et demie (4 s dans une chute). Un mur ne porte personne ; une échelle, si : un `TrussPart`, ou des barreaux de 2 studs de haut au plus. Sortir puis rentrer aussitôt ne soigne pas : il faut attendre 4 secondes. Qui part dans les `LeaveSeconds` (6) secondes après un coup est éliminé par celui qui l'a donné ; 0 pour ne jamais le compter.

**Équipes inégales.** Quand des joueurs partent, des adversaires du jeu comblent le côté vide. Avec `Fill: 0`, un joueur change de côté à son prochain retour.

**Retard du réseau.** Un tir est jugé là où le tireur voyait les autres, `MostBack` (0,25 s) au plus, et jamais avant son tir précédent. Un tricheur peut mentir dans cette limite, pas au-delà. Ce qui vole (Comet, Skipper) est jugé au moment du contact.

Ce qu'aucun serveur ne voit : un programme qui vise à la place du joueur, ou qui enlève le recul de l'image. Le cône qui s'ouvre pendant une rafale reste, lui, au serveur.

## Les adversaires

Ils voient, se retournent, visent de mieux en mieux, ratent et rechargent. Celui qui passe derrière un mur est cherché deux secondes. Sans chemin, un adversaire fait quelques pas ailleurs, puis repart d'une place de départ au bout de 8 secondes.

Mesuré dans `DuelDesDocks`, quatre minutes : aucun ne reste immobile plus de 6 secondes sans cible. Instructions par image, médiane : 6 600 à deux combattants, 20 800 à huit (limite du studio : 200 000).

## Depuis un script

```blood
let Tir = require(game.GetService("ServerScriptService").Tir)
let Parties = require(game.GetService("ServerScriptService").TirParties)
Tir.on_kill({ fighter, by, weapon, head => if by && by.Player { Monnaie.earn(by.Player, 5) } })
Parties.on_end({ mode, winners => print(mode) })
Parties.enter(player)
Parties.start("zone")
Tir.place(Tir.fighter(player), frame)   // tremplin, téléporteur : sinon il est ramené
```

## Limites

- Les équipes sont celles du kit (`Teams` de `TirSettings`), pas celles du kit `equipes`.
- Le retour attend `Players.RespawnTime` (5 s dans Roblox), puis `Safe` secondes de protection.
- Un tremplin, un véhicule, un vol ou un script qui déplace un joueur dans l'arène doit passer par `Tir.place`.
- Les numéros de sons sont vides, comme dans le kit `sons` : sans eux, tout est muet.
- Un adversaire ne saute pas et monte des marches de deux studs au plus.

À essayer dans Roblox Studio, le simulateur ne sait pas le dire : la caméra de Roblox qui garde le recul et l'aide à viser, la souris rendue quand l'écran s'ouvre, les bras levés vers l'arme (R15 et R6), la vitesse, les murs et le temps en l'air mesurés par le serveur dans un escalier, une échelle ou après un vrai saut, surtout avec un mauvais réseau, deux doigts à la fois, une vraie manette, et `StreamingEnabled`.
