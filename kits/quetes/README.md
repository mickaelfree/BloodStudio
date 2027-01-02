# Kit `quetes`

Des quêtes du moment et du jour, et des succès pour toujours : le progrès est visible, la récompense est à prendre. Les réglages sont dans `QuetesSettings` ; les fonctions du module, en tête de `code/server/Quetes.blood`.

## Avec les écrans du jeu

`Screen: false` dans `QuetesSettings` : l'écran, les touches et les boutons du kit ne se posent pas. Le reste marche, et rien n'est à éteindre après coup.

| Pour | Chez le joueur |
| --- | --- |
| la liste, à chaque changement | `ReplicatedStorage.QuetesList.OnClientEvent` : des lignes avec `Id Name List Value Count Reward Money Taken` |
| prendre une récompense | `ReplicatedStorage.QuetesTake:InvokeServer(id)` : `"done"`, `"early"` ou `"failed"` |
