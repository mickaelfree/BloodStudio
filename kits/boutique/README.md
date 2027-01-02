# Kit `boutique`

Une boutique : des objets contre la monnaie du jeu, gardés d'une visite à l'autre, avec son écran. Les réglages sont dans `BoutiqueSettings` ; les fonctions du module, en tête de `code/server/Boutique.blood`.

## Avec les écrans du jeu

`Screen: false` dans `BoutiqueSettings` : l'écran, les touches et les boutons du kit ne se posent pas. Le reste marche, et rien n'est à éteindre après coup.

| Pour | Chez le joueur |
| --- | --- |
| acheter | `ReplicatedStorage.BoutiqueBuy:InvokeServer(id)` : `"bought"`, `"owned"`, `"poor"` ou `"failed"` |
| combien il en a | attribut `Owned_ID` du joueur |
| les objets et leurs prix | `BoutiqueSettings.Items` |
