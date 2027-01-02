# `studio theme --lumiere` dit oui à un jeu reçu, puis le jeu ne se construit plus
`T=$(mktemp -d); build/studio import recu.rbxlx $T/recu; build/studio theme $T/recu --lumiere nuit; build/studio build $T/recu`
Attendu : un refus avant d'écrire, ou une place qui se construit.
Obtenu : `{"ok":true,"lumiere":"nuit",…,"file":"maps/Lumiere.light"}`, code 0 ; puis `build` rend ok:false, « an existing game keeps its own Lighting: change it there ».
Témoin : sans cette commande, `build` passe. `build/studio change $T/recu --at REV --write set ID Brightness 1.5`, avec l'id du Lighting, passe aussi, et change cette seule valeur.
À côté : `build/studio theme $T/recu pirate` passe, mais `Lumiere.play` (à mettre dans `play/`) échoue alors : Brightness 2.1 au lieu de 0.7 en jeu.
Ce qui changerait la conclusion : la première commande refuse, ou la place se construit.
