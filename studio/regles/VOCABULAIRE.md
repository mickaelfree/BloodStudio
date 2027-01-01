# Les mots communs aux petits textes

Pour `regles`, `comportements` et `dialogues` : la même chose s'écrit partout pareil. Un texte prend les mots qu'il lui faut et n'en invente pas un autre pour une chose d'ici. Le français est la forme gardée ; l'anglais donne les mêmes octets.

## La phrase

| Règle | Exemple |
| --- | --- |
| `:` ouvre ce qui se passe | `quand un joueur touche Lave : dégâts 20` |
| `,` sépare deux actions, faites dans l'ordre | `donner 20 Or, message "Bravo"` |
| `#` au début d'une ligne : un commentaire | `# la mine` |
| un texte à lire est entre guillemets | `message "Bonjour {joueur}"` ; aussi `« … »` |
| `{joueur}`, `{vie}`, `{Or}` dans un texte | le nom du joueur, sa vie, sa monnaie |
| majuscules et accents des **mots** : sans importance | `Degats 20` |
| les **noms** sont ceux du jeu ; un article, une majuscule ou un `s` de trop passent s'il n'y a qu'un nom possible | `le coffre` est `Coffre` |
| un nom inconnu est une erreur, avec la ligne et le nom le plus proche | `ligne 3 : « Cofre » n'est pas un objet de la carte. Écrire « Coffre » ?` |
| un temps : nombre et unité | `30 s`, `2 min`, `0,5 s` |

Seul un dialogue met le nom de qui parle devant `:` (`Mia : Bonjour`) ; il n'y a pas de guillemets à cet endroit.

## Quand

| Français | Anglais | Sens |
| --- | --- | --- |
| `quand …` | `when …` | à chaque fois que cela arrive |
| `toutes les 30 s` | `every 30 s` | sans fin |
| `après 120 s` | `after 120 s` | une fois, ce temps après le début |
| `une fois par joueur` | `once per player` | gardé d'une visite à l'autre s'il y a le kit `sauvegarde` |
| `une seule fois` | `only once` | une fois pour tout le serveur |

## Si

| Français | Anglais |
| --- | --- |
| `si … : … , sinon si … : … , sinon : …` | `if … : … , else if … : … , else : …` |
| `et`, `ou` (`et` passe avant) | `and`, `or` |
| `Or >= 50`, `vie < 30` avec `<` `<=` `>` `>=` `=` `!=` | `Or >= 50`, `health < 30` |
| `une chance sur 4` | `one chance in 4` |
| `le joueur est dans Mine` | `the player is in Mine` |
| `Porte est ouverte`, `Porte est fermée` | `Porte is open`, `Porte is closed` |

`sinon` va avec le `si` le plus proche. Sur une seule ligne, tout ce qui suit `si … :` en dépend. `comportements`, où une ligne est un choix, garde les mêmes mots au début de ses lignes.

## Qui

| Français | Anglais | Sens |
| --- | --- | --- |
| `un joueur` | `a player` | celui qui a fait la chose ; la suite parle de lui |
| `pour chaque joueur :` | `for each player :` | tous, un par un |
| `pour chaque joueur dans Mine :` | `for each player in Mine :` | ceux qui y sont |
| `à tous` | `to everyone` | après `message` et `jouer` |
| `un joueur à moins de 30` | `a player within 30` | en studs (`comportements`) |

## Faire

| Français | Anglais | Sens |
| --- | --- | --- |
| `donner 20 Or` | `give 20 Or` | exactement 20, sans les bonus |
| `enlever 20 Or` | `take 20 Or` | une perte : jamais sous zéro |
| `payer 20 Or` | `pay 20 Or` | un prix : s'il manque, rien de la suite n'arrive |
| `dégâts 20`, `soigner 30`, `tuer` | `damage 20`, `heal 30`, `kill` | la vie |
| `message "…"` | `message "…"` | à l'écran de ce joueur |
| `jouer Alarme` | `play Alarme` | un son de `sounds/` |
| `ouvrir Porte`, `fermer Porte` | `open Porte`, `close Porte` | on passe, on ne passe plus |
| `cacher X`, `montrer X` | `hide X`, `show X` | ni vu ni touché, puis comme avant |
| `enlever Coffre` | `remove Coffre` | retiré du jeu |
| `poser Coffre à Plage` | `put Coffre at Plage` | un de plus, à cette place |
| `téléporter à Village` | `teleport to Village` | |
| `attendre 5 s` | `wait 5 s` | la suite vient après |
| `pendant 10 s` | `for 10 s` | puis comme avant |

`enlever` : un nombre et une monnaie, c'est une perte ; un objet, c'est retirer l'objet.

## Réservés

Déjà promis à un autre texte. `regles` ne leur donne pas d'autre sens.

- `dialogues` : `aller à`, `au hasard` (devant des répliques), `une fois`, `quete Pommes`, `scene Arrivee`, `visage joie`.
- `comportements` : `garder`, `suivre`, `fuir vers`, `patrouiller`, `attaquer`, `appeler`, `au hasard`, `en même temps`, `répéter`.
