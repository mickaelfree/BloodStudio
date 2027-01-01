# Kit `actions`

Ce que les joueurs font de leurs mains, une ligne par geste, dans `code/shared/ActionsSettings.blood` :

```
Lines: [
    "action Eteindre sur Feu tenir 2 outil Tuyau jet gain 5",
    "remplir Tuyau a Pompe places 6",
    "propage Feu 20 secondes 60 au plus",
    "porter Habitant vers Ambulance gain 30 temps 60",
],
Names: Table { Eteindre: "Éteindre" },
```

Un nom est celui d'un bloc ou d'un modèle de la carte. Plusieurs `Feu` : le kit les numérote, `Feu1`, `Feu2`… `Names` dit ce que le joueur lit quand le nom ne suffit pas. Dans une fiche de `studio game`, les mêmes lignes vont sous une `zone`.

## Les lignes

| Ligne | Ce qui arrive |
| --- | --- |
| `action VERBE sur CHOSE` | tenir un bouton sur une chose |
| `porter CHOSE vers LIEU` | la prendre, la porter, arriver au lieu ; `vers A ou B` ; sans `vers`, elle sert à `avec` |
| `remplir OUTIL a LIEU places 5` | cet outil se vide, et se remplit là |
| `propage CHOSE 20 secondes 60 au plus` | chacune en fait une autre, sur un sol libre, jamais à travers un mur |
| `change CHOSE en AUTRE 30 secondes` | avec le temps |

| Mot d'une `action` | |
| --- | --- |
| `tenir 2` | secondes, 1 sans ce mot ; à deux, on va deux fois plus vite |
| `outil Tuyau`, `use 2` | le bloc `Tuyau` de la carte le donne en passant près, ou l'objet de ce nom du kit `boutique` ; sans l'un ni l'autre, chacun l'a |
| `avec Foin` | il faut porter du `Foin`, et il sert |
| `gain 5`, `gain 5 Gemmes`, `partage` | à chacun de ceux qui ont aidé, ou partagé entre eux |
| `retour 30` | secondes avant qu'elle revienne (30 sans ce mot) |
| `reste` | elle reste là, à refaire après `retour` : une machine qui retombe en panne |
| `devient Fleur` | une autre chose prend sa place ; elle ressemble à la première `Fleur` de la carte, sinon à `models/Fleur`, sinon au bloc caché `Modele_Fleur` |
| `besoin 120` | une jauge qui se vide en 120 secondes : nourrir, brosser, soigner ; pleine aux trois quarts, elle attend |
| `jet`, `portee 20` | de loin, avec un jet ; de 20 studs |
| `moment` | attendre le signe, puis appuyer aussitôt : pêcher, attraper |

`porter` prend `gain`, `temps` (secondes avant qu'elle reparte chez elle, avec un compte à rebours) et `retour`. Trier, c'est plusieurs lignes `porter` : `porter Verre vers BacVert`, `porter Papier vers BacBleu`.

Une ligne fausse est dite avec son numéro et une ligne juste ; les autres marchent.

Un jardin entier :

```
"action Arroser sur Graine tenir 1 outil Arrosoir devient Pousse",
"change Pousse en Fleur 20 secondes",
"action Cueillir sur Fleur gain 10 devient Graine",
```

## Ce que le kit fait tout seul

- Bouton de Roblox sur chaque chose : E, G ou « . » au clavier, doigt, X, Y ou croix haut à la manette. Outil en main, bras levés, jet, jauge, éclats, bruit (kit `sons`), gain qui monte, flèche vers le lieu.
- **Deux joueurs sur la même chose** : leurs secondes s'ajoutent. Qui a fait moins de la moitié d'une part égale ne gagne rien.
- **Qui porte meurt, part, ou pose** : la chose est aussitôt de retour à sa place.
- **Une chose détruite par un script** pendant qu'on la tient ou la porte : le geste s'arrête, rien n'est payé.
- **Un client modifié** ne gagne rien de loin, sans l'outil, sans attendre, deux fois, ni en volant jusqu'au lieu : le serveur compte les secondes et mesure les distances. Un robot qui reste près et attend, lui, gagne comme un joueur.
- Avec `zones`, une chose d'une zone fermée ne répond pas.

## Pour les autres kits et les scripts

```
Actions.on_done({ player, verb, thing => … })
Actions.on_deliver({ player, thing, place => … })
Actions.on_take({ player, thing => … })
Actions.on_clear({ thing => … })              la dernière de ce nom est faite
Actions.add_rule({ player, verb, object => return true })
Actions.count(player, "Eteindre")   Actions.left("Feu")   Actions.again("Feu")
Actions.give(player, "Tuyau")       Actions.holds(player, "Tuyau")   Actions.drop(player)
```

Une quête de `quetes` : `Kind: "gesture", What: "Eteindre"`, ou `What: "Habitant"` pour ce qu'on apporte. Dans `regles` : `quand Actions.on_deliver : …` et `toutes les 2 min : Actions.again Feu`. Les attributs du joueur comptent cette visite et ne sont pas gardés : `Fait_Eteindre` et `Fait_Eteindre_Feu` pour une action, `Fait_Habitant` et `Fait_porter_Habitant` pour ce qu'on apporte. Rien pour un geste commencé, refusé ou triché. `Fait_propager_Feu`, sur Workspace, compte les copies faites par `propage`.

## Coût

`studio play --count`, tout compris, avec vingt joueurs et leurs vingt écrans calculés ensemble (sur Roblox, chacun a le sien) :

| | image du milieu | image la plus lourde |
| --- | --- | --- |
| personne ne fait rien, soixante herbes qui se propagent | 1 800 | 66 000 |
| vingt joueurs tiennent vingt choses en même temps | 15 000 | 560 000, une fois : les 400 jauges qui apparaissent |

## Limites

- Essayé dans le simulateur, jamais dans Roblox. Le moment exact où `PromptButtonHoldEnded` arrive quand le bouton est tenu jusqu'au bout n'est pas écrit dans sa documentation : le kit accepte les deux ordres, à 0,35 s près.
- Une chose à la fois dans les mains. La porter ne ralentit pas.
- `soigner` un autre joueur : pas encore. Se cacher, voter, suivre : pas ici.
- Une chose posée par `propage` n'est pas dans la carte de départ : une zone fermée par `zones` la protège si l'original est sous `Workspace/ZONE`.
- La carte d'exemple est à l'écart du sol d'un jeu neuf : on n'y va pas à pied.

Épreuves : `kits/tests/actions`, quatorze parties.
