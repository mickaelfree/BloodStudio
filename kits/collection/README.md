# Kit `collection`

Tout ce que le joueur a déjà trouvé : objets récoltés, animaux, achats et trésors cachés, avec une récompense par palier. Les réglages sont dans `CollectionSettings` ; les fonctions du module, en tête de `code/server/Collection.blood`.

## Avec les écrans du jeu

`Screen: false` dans `CollectionSettings` : l'écran, les touches et les boutons du kit ne se posent pas. Le reste marche, et rien n'est à éteindre après coup.

| Pour | Chez le joueur |
| --- | --- |
| l'album et les paliers, à chaque changement | `ReplicatedStorage.CollectionList.OnClientEvent` : les cases (`Name Group Color Found`), puis les paliers (`Percent Need Reward Money Taken`) |
| prendre un palier | `ReplicatedStorage.CollectionTake:InvokeServer(Percent)` : `"done"`, `"early"` ou `"failed"` |
