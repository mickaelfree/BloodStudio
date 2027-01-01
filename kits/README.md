# Morceaux de jeu prêts

```
studio add MonJeu            la liste
studio add MonJeu boutique   ajoute boutique, et ce qu'il lui faut
```

| Kit | Ce qu'il fait |
| --- | --- |
| `sauvegarde` | garde les données de chaque joueur ; contrôle les demandes des clients |
| `monnaie` | gagner, dépenser, afficher, classer |
| `boutique` | objets contre monnaie, avec effets |
| `pets` | œufs, animaux qui suivent, gains en plus |
| `quotidien` | un cadeau par jour |
| `zones` | des zones à ouvrir dans l'ordre, avec barrière, prix et bouton pour y aller |
| `produits` | achats en Robux et passes |
| `recolte` | objets à frapper : ils cassent, rapportent et reviennent |
| `ennemis` | des ennemis de blocs qui attendent, poursuivent, frappent et rapportent ; un bloc `Ennemi_GENRE` de la carte est la place de l'un d'eux |
| `vagues` | des vagues de plus en plus fortes sur le bloc `Arene`, un boss, et la meilleure vague de chaque joueur |
| `butin` | ce que laissent ennemis, récoltes et coffres `Butin_GENRE`, seulement pour qui l'a gagné |
| `echange` | deux joueurs échangent pets et monnaie ; chacun confirme deux fois, rien n'est perdu ni doublé |
| `equipes` | équipes équilibrées, couleurs, points et manches, changement contrôlé |
| `tutoriel` | quelques étapes au premier passage, avec une flèche, jamais revues ensuite |
| `evenements` | gains doublés ou objet rare à heures fixes (UTC), avec compte à rebours et calendrier |
| `menu` | un bouton Menu et une grille de tous les écrans ; un écran y entre tout seul |
| `ameliorations` | des niveaux à acheter, toujours plus chers : gains, force, vitesse, saut |
| `rebirth` | recommencer à zéro contre un gain pour toujours, après deux questions |
| `quetes` | quêtes du moment, du jour et succès, avec récompense à prendre |
| `collection` | l'album de ce que le joueur a trouvé, avec une récompense par palier |
| `musique` | la musique suit le moment, avec un fondu et un réglage ; muette et sans écran tant que les numéros sont vides |
| `attaques` | des attaques avec effets, décidées par le serveur ; `studio vfx MonJeu NOM` les dessine |
| `mouvements` | coups, course, saut, esquive en R15 et R6 ; `studio anim kits/mouvements NOM` les dessine |
| `sons` | attaques, armes, pas, interface, pets, pièces, récolte ; muet tant que les numéros sont vides |

Après l'ajout, changer seulement `code/shared/NOMSettings.blood`. Les fichiers appartiennent alors au jeu : `studio.kits` retient les kits ajoutés, et un kit déjà ajouté n'est plus jamais copié. Une partie de `play/` donnée par un kit contrôle ses réglages d'origine : l'ajuster en même temps qu'eux.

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

## Limites

- `sauvegarde` écrit dans ses propres entrées. Elle ne lit pas l'ancienne sauvegarde d'un jeu existant.
- `produits` prend `ProcessReceipt`, qui n'existe qu'une fois par jeu : `studio add` refuse si un script l'utilise déjà.
- Les œufs payés en Robux sont fermés aux joueurs pour qui Roblox les interdit. Le simulateur ne sait pas jouer ce refus.
- La partie `Vagues.play` compte sur les deux places de Slime de la carte d'exemple : ajuster les numéros si on en ajoute.
- Changer de serveur remet à zéro l'attente d'un coffre du kit `butin`.
- `echange` ne marche que si la sauvegarde des deux joueurs est chargée : dans Roblox Studio, autoriser l'accès aux DataStore. Il échange la première monnaie seulement. Il écrit directement dans la partie `Pets` de la sauvegarde : si `Pets.List` change de forme, changer aussi `Echange.blood`.
- `tutoriel` ne se montre pas à un joueur dont la sauvegarde n'est pas chargée.
- `maps/Evenements.scene` est un exemple, à remplacer.
- Avant de publier, essayer une fois dans Roblox Studio avec l'accès aux DataStore autorisé.

## Ajouter un kit

`kits/NOM/kit.txt` : une phrase, puis `needs KIT`, `alone MOT` (un nom que le jeu ne peut utiliser qu'une fois) et `set RÉGLAGE explication`. Ses fichiers vont dans `code/`, `ui/` et `play/`. Ses épreuves vont dans `kits/tests/NOM`, puis `bash tests/studio_kits.sh`.

Un écran n'a pas de bouton permanent : son script donne à son ScreenGui les attributs `MenuName` (texte) et, au choix, `MenuOrder` (nombre) et `MenuBadge` (`true` ou un nombre : une marque rouge). Il s'ouvre quand l'attribut `OpenPanel` du joueur prend son nom, se ferme quand il en prend un autre, et y écrit "" quand le joueur le ferme. Sans le kit `menu`, il garde son bouton `Open` ; le menu le cache et reprend son dessin `Open.Icon`. Une partie ouvre donc l'écran par `open Ana NOM`, pas par ce bouton.
