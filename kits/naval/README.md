# Kit `naval`

Des navires qui naviguent, se battent et coulent. Le serveur décide de tout.

`studio add JEU naval` donne une mer d'exemple, un port et une escadre. Dans la carte :

| Bloc | Rôle |
| --- | --- |
| `Mer` | son dessus est la mer, et son bord l'arrête : un navire ne sort pas ; plusieurs blocs se suivent ; sans lui, `Sea` de `NavalSettings` (le terrain lisse). Une surface plate, jamais un fluide |
| `Port`, `Port_2`… | on y embarque, répare et achète ; les navires partent devant lui (son côté -Z) ; personne n'y tire ni n'y est blessé |
| `Tresor` | une caisse qui flotte : naviguer dessus rapporte `Treasure`, puis elle revient |
| `Escadre_ID` | la place d'une escadre de `Squadrons` ; le bloc est caché en jeu |

Tout le reste qui a une collision et dépasse de l'eau est une île : on s'y échoue.

| | Clavier, souris | Manette | Doigt |
| --- | --- | --- | --- |
| Avancer, reculer | W S, flèches | stick gauche, A et B | deux pédales à droite |
| Barre | A D, flèches | stick gauche, croix | deux flèches à gauche |
| Viser | la souris montre la mer ou un navire | la caméra ; l'ennemi le plus proche de son axe est pris, avance comprise | comme la manette |
| Tirer, torpille | clic ou espace, Q | gâchettes droite et gauche | deux boutons à droite |
| Rentrer au port | H | Y | bouton `Port` |

## Le contrat d'un modèle

Un fichier `models/NOM`, nommé dans `Model` d'un navire. Sans lui, le kit fait un navire de blocs avec `Long`, `Wide`, `Turrets` et `Side`.

| Quoi | Ce qu'il faut |
| --- | --- |
| le modèle | un `Model`, l'avant vers -Z, la flottaison à Y = 0 **du modèle** |
| `Coque` | la pièce principale (`PrimaryPart`) ; la mer la coupe ; plus longue (Z) que large (X) |
| `Place` | `Attachment` : le pont sous les pieds du capitaine |
| `Tourelle1`, `Tourelle2`… | des pièces, sans trou dans les numéros. Attribut `Arc` : débattement total en degrés (0 à 360), moitié de chaque côté du repos. Attribut `Cap` : direction au repos, comme une boussole vue du dessus : 0 l'avant, 90 tribord (+X), 180 l'arrière, -90 bâbord |
| `Bouche1`, `Bouche2`… | `Attachment` dans chaque tourelle, au bout de chaque canon : un obus chacun |
| `Sillage1`, `Sillage2` | `Attachment` à l'arrière, un de chaque bord |
| `Fumee1`… | `Attachment` aux cheminées ; facultatif |
| `Flamme1`… | `Attachment` où la coque brûle |

Une tourelle tourne autour de son pivot (`PivotOffset`, sinon son milieu). Ce qui est rangé dans une tourelle, ou tenu à elle par un joint, tourne avec elle ; tout le reste suit la coque. Le kit soude les pièces lui-même : ancrées ou non, peu importe.

`NavalModele.check(modèle)` rend une ligne par faute, avec le nom de la pièce et ce qu'il faut ; au lancement, la console les dit : `Naval: models/Cuirasse: Tourelle3: the attribute Arc is missing (a number from 0 to 360)`.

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
