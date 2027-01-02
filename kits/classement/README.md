# Kit `classement`

Les meilleurs de tous les serveurs sur un panneau dans la carte : du jour, de la semaine et de toujours, avec la place de chacun et un podium. Les réglages sont dans `ClassementSettings` ; les fonctions du module, en tête de `code/server/Classement.blood`.

## Avec les écrans du jeu

`Screen: false` dans `ClassementSettings` : l'écran, les touches et les boutons du kit ne se posent pas. Le reste marche, et rien n'est à éteindre après coup.

Les panneaux et le podium de la carte restent : seuls la fenêtre et son bouton s'en vont.

| Pour | Chez le joueur |
| --- | --- |
| une liste | attribut `ID_Day`, `ID_Week` ou `ID_Ever` de `ReplicatedStorage.ClassementState` : du JSON, une ligne `[UserId, nom, score, place]` par joueur |
| son score et sa place | attributs `Top_ID_Day` et `Place_ID_Day` du joueur ; une place de -300 : au-delà des 300 premiers |
