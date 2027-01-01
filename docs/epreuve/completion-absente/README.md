# L'éditeur de scripts ne complète pas un nom, et ne va pas à sa définition

Attendu : après `coin.Anc`, une liste qui propose `Anchored` (mission, ligne 258).
Obtenu : rien, même avec Ctrl Espace ; l'image montre le texte seul. `key F12` : « n'est pas un geste ».
Commande (ICI = ce dossier, T = un dossier vide) :
`cp -r games/CoinRush $T/j; build/bloodstudio-desk $T/j --gestes $ICI/completion.gestes --image $T/c.png`, puis regarder l'image.
Témoin sain : `--gestes $ICI/sain.gestes` ouvre le même script, l'enregistre et le vérifie.
Les noms existent pourtant : `build/studio api show Part.Anchored`, et `studio check` propose `Anchored` pour `Anchord`.
La conclusion change si une liste paraît, ou si une autre touche la montre.
