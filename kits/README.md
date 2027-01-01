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
- Avant de publier, essayer une fois dans Roblox Studio avec l'accès aux DataStore autorisé.

## Ajouter un kit

`kits/NOM/kit.txt` : une phrase, puis `needs KIT`, `alone MOT` (un nom que le jeu ne peut utiliser qu'une fois) et `set RÉGLAGE explication`. Ses fichiers vont dans `code/`, `ui/` et `play/`. Ses épreuves vont dans `kits/tests/NOM`, puis `bash tests/studio_kits.sh`.
