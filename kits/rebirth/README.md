# Kit `rebirth`

Recommencer à zéro contre un gain pour toujours, après deux confirmations. Les réglages sont dans `RebirthSettings` ; les fonctions du module, en tête de `code/server/Rebirth.blood`.

## Avec les écrans du jeu

`Screen: false` dans `RebirthSettings` : l'écran, les touches et les boutons du kit ne se posent pas. Le reste marche, et rien n'est à éteindre après coup.

| Pour | Chez le joueur |
| --- | --- |
| recommencer | `ReplicatedStorage.RebirthStart:InvokeServer(player:GetAttribute("Rebirths"))` : `"done"`, `"poor"`, `"most"` ou `"failed"` |
| le prix, le nombre de fois | attributs `RebirthPrice` (0 : plus aucune fois) et `Rebirths` du joueur |
| ce qui repart à zéro, ce qui reste | attributs `Lost` et `Kept` de `RebirthStart` ; `More` : quelque chose sans nom repart aussi |

L'écran du kit demande deux fois avant de recommencer : le tien doit le faire aussi.

## Une règle du jeu

`Rebirth.add_rule(function(player) return player:GetAttribute("KingBeaten") or "Beat the king first" end)`, sur le serveur : vrai, il peut recommencer ; faux ou rien, non ; un texte, non, et l'écran le montre. Toutes les règles doivent dire oui. Une règle qui échoue refuse aussi, avec un avertissement : ce qui repart à zéro ne se rend pas. Rien n'est payé avant la réponse. Pour un écran du jeu, `RebirthStart` répond `"rule"`, puis ce texte.
