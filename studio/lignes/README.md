# lignes : la ligne du Blood derrière chaque ligne du Luau

`studio ligne JEU "ServerScriptService.Boutique:97: attempt to index nil"` dit le fichier et la ligne de l'auteur, le nom qui est vide et qui appelait. Avec un fichier de messages collés : rangés par cause, la plus fréquente d'abord. `--table SCRIPT` donne la table entière, `--json` pour une machine.

```blood
let t = lignes.table(source)?              // les deux Blood : avec ou sans `//! luau`
t.lines[n - 1]                             // ligne du Blood de la ligne n du Luau, 0 sans auteur
t.line_of(n, message)                      // la même ; le message choisit quand le Luau réunit plusieurs lignes
t.all_at(n)                                // toutes les lignes du Blood réunies là

let b = lignes.book(files)                 // File { path: "code/server/Main.blood", text }
b.told(text)                               // un message entier, avec la cause et l'appelant
b.places(text); b.spot(place, message)     // les scripts nommés ; un seul endroit
```

Un point d'arrêt fait le chemin inverse : chercher dans `t.lines` la première ligne du Luau dont la valeur est celle du Blood, ou la suivante.

Un jeu reçu garde le Luau de son auteur : `lignes.with_base(files, base/Place.rbxl)` le lit, pour chaque script que personne n'a changé depuis.

Le Luau produit est relu et ses nœuds marchent avec ceux du Blood : rien n'est ajouté au jeu, et la table ne se fait que si une erreur est montrée. L'épreuve la fait pour tous les scripts des kits et des jeux.

`correctifs/` : ce que ce paquet change dans `studio/sim` (qui appelait, `studio play --mots`), `studio/forge` (les lignes de l'auteur partout, `--rates`, une partie trop longue, `studio test`) et `studio/desk` (la ligne d'une erreur). À effacer une fois appliqués.
