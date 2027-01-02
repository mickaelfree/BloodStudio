# Kit `arbre`

Un arbre d'améliorations pour une longue progression : des branches, des liens, des niveaux, des choix qui se ferment l'un l'autre ; trois arbres prêts. Les réglages sont dans `ArbreSettings` ; les fonctions du module, en tête de `code/server/Arbre.blood`.

## Avec les écrans du jeu

`Screen: false` dans `ArbreSettings` : l'écran, les touches et les boutons du kit ne se posent pas. Le reste marche, et rien n'est à éteindre après coup.

| Pour | Chez le joueur |
| --- | --- |
| acheter un niveau | `ReplicatedStorage.ArbreBuy:InvokeServer(id, niveau_actuel)` : `"done"`, `"poor"`, `"locked"`, `"closed"`, `"max"` ou `"failed"` |
| ses niveaux | `ArbreRegles.levels(player:GetAttribute("Arbre"))` |
| l'arbre, un prix, un état | `ArbreRegles.read()`, `.price(arbre, niveaux, id)`, `.state(arbre, niveaux, id)` |
