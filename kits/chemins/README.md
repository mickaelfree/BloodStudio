# Kit `chemins`

Où marcher, lu et non cherché : `studio chemins JEU` calcule tout sur l'ordinateur, le jeu lit la réponse.

```
studio add JEU chemins       le kit
studio chemins JEU           la carte des chemins, `studio make` la refait ensuite quand le jeu change
```

```blood
let Chemins = require(script.Parent.Chemins)
let way = Chemins.path(ici, la_bas)          // way.Points, way.Kinds ; nil et pourquoi s'il n'y en a pas
Chemins.walk(personnage, la_bas)             // un personnage de Roblox y va tout seul
```

Toutes les fonctions : en tête de `code/server/Chemins.blood`. Une troupe : `code/server/CheminsFoule.blood`. Tout est du côté serveur : un téléphone ne reçoit rien.

`path` donne les six prochains polygones, soit quelques secondes de marche ; `way.More` dit qu'il y a une suite : redemander en arrivant. `whole` donne tout d'un coup.

## Mesuré

Vingt cartes toujours les mêmes (labyrinthes, pièces, blocs tournés, deux étages, rochers ronds), 400 demandes. Refaire : `cd studio && blood test chemins`. Le témoin marche sur les cellules mêmes, puis coupe ses coins.

| | |
| --- | --- |
| instructions pour un chemin | 1 450 au milieu, 2 030 au pire |
| plus long que le meilleur | 1,1 % en moyenne, 36 % au pire |
| perdus, inventés, à travers un mur | 0 |
| première fois qu'on passe quelque part | 400 de plus par polygone jamais lu ; six par image sont lus d'avance |

| Vingt corps contre vingt, un passage d'un seul corps | arrivés |
| --- | --- |
| chacun pour soi | 20 sur 40 après 90 s |
| avec le tour de rôle | 40 sur 40 en 31 s |
| le même, dix pas par seconde au lieu de trente | 40 sur 40 en 37 s |

Une troupe serrée coûte environ 500 instructions par corps et par pas. Dix pas par seconde suffisent pour des ennemis.

## Un but hors du sol

Le chemin finit toujours sur le sol : l'endroit le plus proche du but, à 8 studs au plus, sans mur entre les deux. Derrière un mur, dans une pièce sans porte ou en plein ciel : `nil, "sol"`. `Chemins.ground(ici)` rend ce même endroit.

## Portes

Un bloc dont le nom commence par `Porte_` (ou dit dans `chemins.txt` ; `Wall_NOM` aussi, dans un jeu plus ancien, pour une zone ou une `barriere`) est une porte. Le kit la suit seul : cachée, déplacée, détruite ou refermée, le chemin d'après en tient compte, sans rien recalculer. `Chemins.door(nom, ouverte)` pour une porte qui n'est pas un bloc. Un `PathfindingModifier` avec `PassThrough` laisse toujours passer ; un `PathfindingLink` devient un passage.

## Lui, `EnnemisChemins` ou `PathfindingService`

| | connaît | prix |
| --- | --- | --- |
| `chemins` | la carte telle qu'elle est quand le jeu commence, ses portes, sauts et échelles | presque rien |
| `EnnemisChemins`, du kit `ennemis` | ce qui change pendant le jeu ; à pied seulement | une recherche, partagée par ceux qui vont au même endroit |
| `PathfindingService` | tout, d'après Roblox | une attente à chaque demande ; le simulateur répond une ligne droite |

Le kit `ennemis` lit `chemins` s'il est là et cherche lui-même ailleurs : rien à choisir. Pour comparer à `PathfindingService` dans le vrai Roblox : `studio chemins DOSSIER essai`, ouvrir la place, lire la fenêtre Output.

## Limites

- Un mur qui arrive pendant le jeu et n'est pas une porte n'est pas connu. Le faire avant la première seconde, ou relancer `studio chemins`.
- `walk` : le simulateur ne soulève pas un corps qui saute. Les sauts sont prouvés sur la carte, jamais joués dans Roblox ; les échelles non plus.
- Une troupe n'évite pas les joueurs ni les corps d'une autre troupe.
- Jamais mesuré dans Roblox Studio ni sur un vrai serveur.
