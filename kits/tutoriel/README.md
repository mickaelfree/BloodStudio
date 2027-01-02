# Kit `tutoriel`

Un tutoriel au premier passage : trois à six étapes courtes, une flèche vers l'objet ou le bouton, chaque étape finie dès que le joueur fait le geste, jamais revue ensuite. Les réglages sont dans `TutorielSettings` ; les fonctions du module, en tête de `code/server/Tutoriel.blood`.

## Avec les écrans du jeu

`Screen: false` dans `TutorielSettings` : l'écran, les touches et les boutons du kit ne se posent pas. Le reste marche, et rien n'est à éteindre après coup.

Ni texte ni flèche, mais les étapes avancent : le kit dit toujours au serveur que le joueur a sauté, ouvert un écran ou touché le bouton `Target`.

| Pour | Chez le joueur |
| --- | --- |
| l'étape du moment | attribut `TutorialStep` du joueur (absent : fini), puis `TutorielSettings.Steps[n].Text` et `.Target` |
| tout passer | `ReplicatedStorage.TutorielDone:FireServer(n, "skip")` |
