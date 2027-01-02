# Kit `musique`

Une musique qui suit le jeu (calme, ennemi proche, combat, boss, victoire, endroit, nuit), d'un état à l'autre sur un temps fort, et un réglage pour la baisser ou la couper, gardé d'une visite à l'autre. Les réglages sont dans `MusiqueSettings`.

## Avec les écrans du jeu

`Screen: false` dans `MusiqueSettings` : l'écran, les touches et les boutons du kit ne se posent pas. Le reste marche, et rien n'est à éteindre après coup.

La musique joue et change toute seule.

| Pour | Chez le joueur |
| --- | --- |
| choisir le volume, de 0 à 5, et le garder | `ReplicatedStorage.MusiqueKeep:FireServer(3)` |
| le lire | attribut `MusicLevel` du joueur |
