# Kit `quetes`

Des quêtes du moment et du jour, et des succès pour toujours : le progrès est visible, la récompense est à prendre. Les réglages sont dans `QuetesSettings` ; les fonctions du module, en tête de `code/server/Quetes.blood`.

## Avec les écrans du jeu

`Screen: false` dans `QuetesSettings` : l'écran, les touches et les boutons du kit ne se posent pas. Le reste marche, et rien n'est à éteindre après coup.

| Pour | Chez le joueur |
| --- | --- |
| la liste, à chaque changement | `ReplicatedStorage.QuetesList.OnClientEvent` : des lignes avec `Id Name List Value Count Reward Money Taken` |
| prendre une récompense | `ReplicatedStorage.QuetesTake:InvokeServer(id)` : `"done"`, `"early"` ou `"failed"` |

## Sans rien presser

- `Auto: true` : la récompense est donnée dès que le but est atteint. L'écran dit « fait » ; un écran du jeu reçoit les noms des quêtes payées en second argument de `QuetesList`, et le serveur, `Quetes.on_take`. Si `monnaie` refuse, la récompense attend comme d'habitude.
- `Ahead: true` : ce que le joueur fait compte aussi pour les quêtes de `Now` pas encore affichées. Sans lui, une quête ne compte qu'à partir du moment où elle se voit, sauf les objets, zones et recommencements déjà là.
- Changer l'un ou l'autre dans un jeu en ligne ne perd rien.
