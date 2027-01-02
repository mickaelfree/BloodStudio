# Kit `naval`

Des navires qui naviguent, se battent et coulent. Le serveur décide de tout.

`studio add JEU naval` donne une mer d'exemple, un port et une escadre. Dans la carte :

| Bloc | Rôle |
| --- | --- |
| `Mer` | son dessus est la mer, et son bord l'arrête : un navire ne sort pas ; plusieurs blocs se suivent ; sans lui, `Sea` de `NavalSettings` (le terrain lisse). Une surface plate, jamais un fluide |
| `Port`, `Port_2`… | on y embarque, répare et achète ; les navires partent devant lui (son côté -Z) ; personne n'y tire ni n'y est blessé |
| `Tresor` | une caisse qui flotte : naviguer dessus rapporte `Treasure`, puis elle revient |
| `Escadre_ID` | la place d'une escadre de `Squadrons` ; le bloc est caché en jeu |

**Avec le terrain lisse de Roblox** : l'eau du terrain, `Sea` à la hauteur de sa surface ; ses îles et son fond sont lus comme les blocs. Pour arrêter les navires au bord, ajouter un bloc `Mer` invisible de la taille de la mer, son dessus à la même hauteur.

Tout le reste qui a une collision et dépasse de l'eau est une île : on s'y échoue.

| | Clavier, souris | Manette | Doigt |
| --- | --- | --- | --- |
| Avancer, reculer | W S, flèches | stick gauche, A et B | deux pédales à droite |
| Barre | A D, flèches | stick gauche, croix | deux flèches à gauche |
| Viser | la souris montre la mer ou un navire | la caméra ; l'ennemi le plus proche de son axe est pris, avance comprise | comme la manette |
| Tirer, torpille | clic ou espace, Q | gâchettes droite et gauche | deux boutons à droite |
| Turbo, arme lourde, ruse | Maj, Q, F, ou les trois boutons du bas | L1, L2, R1 | les trois boutons du bas |
| Rentrer au port | H | Y | bouton `Port` |

## Le contrat d'un modèle

Un fichier `models/NOM` ou `models/NavireNOM`, nommé dans `Model` d'un navire. Sans lui, le kit fait un navire de blocs avec `Long`, `Wide`, `Turrets` et `Side`.

| Quoi | Ce qu'il faut |
| --- | --- |
| le modèle | un `Model`, l'avant vers -Z, la flottaison à Y = 0 **du modèle** |
| `Coque` | la pièce principale (`PrimaryPart`) ; la mer la coupe, ou passe juste dessous si la carène est une autre pièce ; plus longue (Z) que large (X) |
| `Place` | `Attachment` : le pont sous les pieds du capitaine |
| `Tourelle1`, `Tourelle2`… | des pièces, sans trou dans les numéros. Attribut `Arc` : débattement total en degrés (0 à 360), moitié de chaque côté du repos. Attribut `Cap` : direction au repos, comme une boussole vue du dessus : 0 l'avant, 90 tribord (+X), 180 l'arrière, -90 bâbord |
| `Bouche1`, `Bouche2`… | `Attachment` dans chaque tourelle, au bout de chaque canon : un obus chacun |
| `Sillage1`, `Sillage2` | `Attachment` à l'arrière, un de chaque bord |
| `Fumee1`… | `Attachment` aux cheminées ; facultatif |
| `Flamme1`… | `Attachment` où la coque brûle |

Une tourelle tourne autour de son pivot (`PivotOffset`, sinon son milieu). Ce qui est rangé dans une tourelle, ou tenu à elle par un joint, tourne avec elle ; tout le reste suit la coque. Le kit soude les pièces lui-même : ancrées ou non, peu importe.

`NavalModele.check(modèle)` rend une ligne par faute, avec le nom de la pièce et ce qu'il faut ; au lancement, la console les dit : `Naval: models/Cuirasse: Tourelle3: the attribute Arc is missing (a number from 0 to 360)`.

## Les ennemis

Un bloc `Escadre_ID` suit la ligne `ID` de `Squadrons`. Deux sortes :

- **Une escadre** (`Ships`) : ces navires restent autour du bloc, et chacun revient `Return` secondes après son naufrage.
- **Un lieu de chasse** (`Near`) : rien n'existe tant que personne n'entre dans ses `Radius` studs. Puis `Near` navires pour chaque capitaine, pris dans `Mix` l'un après l'autre, sortent de la brume `Gap` studs devant lui ; le premier tout de suite. `Facing` : combien tirent sur un même capitaine, les autres tournent autour. À plusieurs, chacun a les siens, même côte à côte : qui n'en a aucun est servi d'abord, et sous `Most` ils se partagent. Ceux d'un capitaine parti vont à qui a de la place, sinon ils disparaissent en quelques secondes. Tout le monde parti, ils disparaissent loin des yeux. `Most` navires d'escadres au plus pour tout le serveur.

`Act` d'un navire, ou `Acts` dans une escadre :

| Mot | Ce qu'il fait |
| --- | --- |
| `side` (sans ce mot) | approche, puis tient le cap où le plus de ses canons portent |
| `circle`, `far` | tourne autour ; reste au bout de sa portée |
| `pair` | prend l'autre côté que son voisin |
| `ram` | fonce : `Ram` de dégâts, et perd un quart de sa vie |
| `under` | sous l'eau, où aucun obus ne va ; remonte pour tirer. Une torpille l'atteint toujours |
| `hide` | immobile jusqu'à ce qu'on approche ou qu'on le touche |
| `drift`, `flee` | dérive ; s'enfuit |

`Sold: false` : un navire que seul le serveur mène, sans prix. Avec `Speed: 0`, c'est un fort : il reste où est son bloc, à terre aussi, tire et se détruit.

**Un chef** : `Boss: true`. Sa vie est à l'écran de qui est à moins de 600 studs. Ses tourelles prennent les coups d'abord : la coque n'en reçoit qu'un tiers tant qu'il en reste une, et une tourelle détruite (`TurretHealth`, part de la vie) ne tire plus. Chacun est payé selon ses coups.

**Couleurs** : les pièces d'un modèle qui portent l'attribut `Camp` (1, 2, 3) prennent `Paint: [Color3, Color3, Color3]` de l'escadre, sinon du navire ; pour un joueur, `Naval.paint(joueur, couleurs)`, gardées jusqu'à son départ.

## Ce qu'un navire fait en plus

`Skills: ["boost", "missile", "smoke"]` sur un navire : une chose par bouton (`Kind`). Chacune a sa ligne dans `Skills` : `Every`, le temps entre deux, et ses nombres. Les ennemis s'en servent aussi.

| Bouton | Mots |
| --- | --- |
| `move` | `boost` : plus vite quelques secondes |
| `heavy` | `missile` tourne vers sa proie ; `broadside` tous les canons du bord, chargés ou non ; `salvo` trois fois de suite ; `plane` des bombes en ligne ; sans rien ici, `Torpedoes` |
| `trick` | `smoke` : plus personne ne vise ce navire, et un missile le perd ; `mines` derrière lui ; `stern` : un canon vers qui le suit |

## Les caisses et la cale

`Crates: 2, Coins: 10` sur un navire que le serveur mène, ou dans son escadre : coulé, il laisse deux caisses. Elles viennent seules à bord d'un navire proche qui a de la place (`Hold`, sa cale) ; pendant `First` secondes, seulement pour qui l'a coulé. La cale se vend d'un coup en entrant dans un port. Un capitaine coulé laisse la part `Lost` de sa cale sur l'eau, `Seconds` secondes, pour tout le monde ; le reste lui est payé. Sans `Hold`, un navire ne ramasse rien. Quitter le jeu en mer perd ce que la cale contient.

## Depuis un script

```blood
let Naval = require(game.GetService("ServerScriptService").Naval)
Naval.add_rule({ player, id => return if player.GetAttribute("Licence") { true } else { "You need a licence" } })
Naval.on_sink({ model, by, player => if by { print("${by.Name} sank ${model.GetAttribute("Ship")}") } })
Naval.boost(Naval.ship(player), 1.5, 4)
```

Toutes les fonctions sont en tête de `code/server/Naval.blood`.

## Comment c'est fait

- **Une seule loi** (`NavalRoute`) pour le serveur et le joueur à la barre : il voit son navire partir tout de suite, puis se rapproche de ce que dit le serveur. C'est le principe du kit `vehicule`. Ses pièces mobiles ne sont pas reprises : elles déplacent chaque pièce ; ici tout est soudé à la coque, et un navire bouge par une seule valeur.
- **Un message pour toute la flotte**, dix fois par seconde, 24 octets par navire.
- **La houle** vient de l'heure du serveur : la même sur chaque écran, sans message. Elle change ce qu'on voit, jamais ce qui est touché.
- **Les obus** : le serveur envoie leur départ ; chaque écran suit la même courbe. Le joueur dit seulement où il regarde et qu'il tire.
- **Coque** : avant, milieu, arrière. Une section trop touchée brûle (`Burns`), puis prend l'eau (`Leaks`) ; l'avant ouvert ralentit, l'arrière ouvert gêne la barre. L'équipage répare après `Crew` secondes sans coup ; au port, tout revient.
- **Les escadres** pensent deux fois par seconde, chacune à son tour, et ne bougent pas quand personne n'est à moins de `See` studs. Chaque navire prend le cap où le plus de ses canons portent, s'écarte des autres et des côtes, recule s'il est retenu, et fuit sous `Flee`.

## Ce qu'on voit

![Chaque effet, avant et après](images/effets-avant-apres.png)

- `NavalEclats` : ce qui a une forme, en blocs et cylindres (flamme de bouche, anneau d'écume, colonne d'eau, débris). Jamais de boule : sur l'eau, on croit voir une balle. Douze pièces au plus par effet, reprises d'une fois à l'autre.
- `NavalGrains` : ce qui n'en a pas, en particules (fumée, embruns, étincelles, feu, nuages, écume couchée sur l'eau, qui dure moins d'une seconde), avec les deux images que Roblox a déjà. Rien n'est à envoyer.
- **Le sillage** s'ouvre de 19 degrés de chaque côté. Ses bras s'allongent avec la vitesse et se courbent quand le navire tourne.
- **Une épave** prend de la gîte, tient un instant, roule, puis glisse. Touchée au milieu, elle se retourne.
- La fumée monte quel que soit le sens des repères `Fumee` et `Flamme` du modèle.

**Un écran ne dépasse jamais `Budget`** (`NavalSettings`), celui de `studio/effets` : 260 particules, 110 pièces et 10 bandes sur un téléphone ; 700, 260 et 24 sur un ordinateur. Les navires les plus proches sont servis d'abord : bandes qui s'effacent, puis deux barres simples, puis rien. Ce qui n'a pas de place ne se montre pas. Caisses, mines, missiles et obus en vol ne sont pas comptés. Prouvé avec soixante navires qui se battent : `kits/tests/naval/play/Fifty.play`.

## Mesuré

Dans le simulateur, serveur et un joueur ensemble, en instructions par image (limite du studio : 200 000) :

| Partie | D'habitude | Au pire |
| --- | --- | --- |
| `Fleet.play` : 20 navires et un cuirassé | 22 000 | 62 000 |
| `Sixty.play` : 59 navires et un cuirassé, tous au combat | 131 000 | 193 000 |

`studio play JEU --count` le redit. Les douze navires les plus proches bougent à chaque image, tourelles comprises. Plus loin, une image sur deux, puis sur quatre, et les tourelles quatre fois par seconde. Sur le serveur, un obus ne regarde que les navires de son carré de mer, et un dixième de la flotte décide à chaque pas.

Le joueur reçoit 10 messages par seconde, de 504 octets au plus ; 9 de plus par seconde en plein combat.

## Limites

- **Rien n'a été essayé dans Roblox.** À y voir : le capitaine soudé à la coque, la caméra de Roblox qui recule avec la taille du navire, deux doigts à la fois, une vraie manette, et les effets, regardés seulement en film dans le studio. `studio replay --at` ne dessine pas les particules ni les `Trail`.
- Un seul joueur par navire ; personne ne marche sur le pont, et rien d'autre que la mer, les îles et les obus n'arrête un navire.
- **Sous un pont ou une arche** : un navire passe si rien n'est à moins de `Mast` studs de la mer (55). Plus bas, le pont arrête tous les navires comme une île, même une barque. Les pieds arrêtent toujours, et un obus éclate sur la voûte. Il faut une collision qui suit la forme : une arche en un seul `MeshPart` demande `PreciseConvexDecomposition`, sinon Roblox peut remplir le passage. Une arche creusée dans le Terrain est lue par cases de quatre studs : pleine à plus de la moitié, une case est du rocher.
- Le fond est lu par carrés de quatre studs, gardés 30 secondes : un poteau plus mince peut être manqué, et une île qui apparaît est vue après ce temps.
- Un joueur à pied marche sur le bloc `Mer` s'il a une collision ; sans elle, il tombe.
- Une coque est touchée comme une boîte : un obus peut toucher dans le vide au-dessus d'un pont bas.
- Le client voit la position de tous les navires, comme tout jeu dont les messages vont à tous.
- Avec `StreamingEnabled`, ranger les blocs `Mer` dans un `Model` dont `ModelStreamingMode` est `Persistent`.
