# Kit `lieux`

Un salon, des groupes, une file d'attente entre tous les serveurs, un départ ensemble dans un serveur réservé, puis le retour avec son groupe et ses gains. Un seul lieu suffit : le même, dans un serveur à part.

`studio add MonJeu lieux`, puis `Places` dans `code/shared/LieuxSettings.blood`. Dans la carte :

| Nom | Rôle |
| --- | --- |
| bloc `Voyage_ID` | le chef du groupe s'y tient : le groupe part (au choix, l'écran « Play together » le fait aussi) |
| bloc `Arrivee_ID` | où l'on arrive ; sans lui, au départ du jeu |
| dossier `Lieu_ID` | gardé seulement dans les serveurs de ce lieu ; `Lieu_Home` : dans le salon |

Ce qui se passe là-bas est au jeu :

```blood
let Lieux = require(game.GetService("ServerScriptService").Lieux)
Lieux.on_start({ players, place => … })   // tout le monde est là, ou ceux venus à temps
Lieux.on_end({ players, place => … })     // juste avant le retour : donner ses prix
Lieux.finish()                            // la fin, maintenant
```

Les autres fonctions sont en tête de `Lieux`. `Lieux.here()` dit `"Home"` au salon, sinon l'`Id` du lieu.

## Un ou plusieurs lieux Roblox

- **Un seul** : `Place: 0`. La carte contient le salon et le reste ; les dossiers `Lieu_ID` allègent chaque serveur.
- **Plusieurs** : le même fichier publié dans chaque lieu du jeu, et le numéro de chacun dans `Place`, celui du salon dans `Home`. Chaque serveur reconnaît son lieu à son numéro.

## Ce qui se passe quand…

| | La suite | Le message |
| --- | --- | --- |
| personne dans la file | on attend, avec le temps passé ; « Cancel » arrête | « searching... 0:12 » |
| la file ne répond pas | quatre essais, puis on est libre | « No trip for now » |
| la sauvegarde d'un seul ne s'écrit pas | tout le groupe reste | « Progress could not be saved » |
| Roblox refuse l'appel | `Tries` essais, puis tout le groupe reste | « The trip failed: nothing is lost » |
| un joueur ne part pas, les autres oui | encore `Tries` essais, puis « Join them » le mène à eux | « Your group left without you » |
| un ami en retard | on commence après `ArriveSeconds` ; il entre quand il arrive | « Waiting for the others: 3/4 », puis « Some friends could not come » |
| quelqu'un quitte le jeu en route | il revient au salon avec ce qu'il avait | |
| le lieu ne sait pas pourquoi il est là | tous rentrent | « This place was not meant for you » |
| le retour rate | encore toutes les dix secondes ; ce qu'on a reste sauvé sur place | « The trip failed » |

## Ce qui n'est jamais cru

- La sauvegarde est écrite et rendue avant le départ (`Sauvegarde.lend`), reprise à l'arrivée, ou ici si le départ rate (`take_back`). Entre les deux, rien ne change. Argent et objets ne passent pas par le voyage.
- Le lieu, les joueurs attendus et les groupes sont écrits par le serveur dans la mémoire commune, sous le numéro du serveur réservé. `TeleportData` n'est pas lu.
- Un client envoie un `Id` de la liste ou le numéro d'un joueur présent. Un joueur qui arrive seul dans un lieu de voyage est renvoyé sans rien.
- Dans le Creator Hub, mettre « Access Control for Places » sur **Secure** : un client ne peut alors plus changer de lieu lui-même.

## Limites

- **Jamais essayé sur Roblox** : tout est prouvé dans le simulateur, avec de vrais serveurs séparés.
- Roblox Studio, mode Test : `PrivateServerId` y est toujours vide. L'arrivée n'est pas reconnue. Essayer en Team Test ou en ligne.
- On invite seulement un joueur du même serveur. Un groupe ne se coupe pas dans la file : il attend d'entrer en entier.
- Un départ se fait 3 secondes environ après que le compte est bon. La file lit 100 groupes à la fois par lieu.
- Xbox et PlayStation sans jeu croisé arrivent dans un autre serveur, avec le même numéro : le groupe y est incomplet.
- Un voyage oublié après une heure : qui arrive plus tard trouve un salon vide.
- Demande le kit `sauvegarde` d'aujourd'hui : `studio add JEU --update --write` dans un jeu plus ancien.
- Les kits `manches` et `donjon` restent sur une carte ; pour les jouer dans un lieu à part, les mettre dans `Lieu_ID`.

Une partie avec plusieurs serveurs commence par la ligne `servers` : voir [le simulateur](../../studio/sim/README.md#plusieurs-serveurs).

D'après la documentation de Roblox ([changer de lieu](https://create.roblox.com/docs/projects/teleport), [mémoire commune](https://create.roblox.com/docs/cloud-services/memory-stores)) et l'idée des modules de NevermoreEngine notés dans `references/candidats.blood` ; aucun code repris.
