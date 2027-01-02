# Kit `quotidien`

Un cadeau par jour, plus grand quand le joueur revient chaque jour. Les réglages sont dans `QuotidienSettings` ; les fonctions du module, en tête de `code/server/Quotidien.blood`.

## Avec les écrans du jeu

`Screen: false` dans `QuotidienSettings` : l'écran, les touches et les boutons du kit ne se posent pas. Le reste marche, et rien n'est à éteindre après coup.

| Pour | Chez le joueur |
| --- | --- |
| prendre le cadeau | `ReplicatedStorage.QuotidienTake:InvokeServer()` : vrai s'il est donné |
| le jour et le cadeau | attributs `DailyStreak` (0 : déjà pris aujourd'hui) et `DailyGift` du joueur |
