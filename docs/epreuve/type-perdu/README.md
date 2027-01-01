# `studio build` perd un type inconnu dans le RBXL sans le redire

Attendu : `build` nomme ce que `build/NOM.rbxl` (le seul fichier que `push` envoie) n'a pas.
Obtenu : `"issues":[]`, et le RBXL a la même empreinte avec et sans la propriété `Gigawatts`.
Commande (ICI = ce dossier, T = un dossier vide) :
`for x in sain jeu; do build/studio import $ICI/$x.rbxlx $T/$x; build/studio build $T/$x; done` : comparer les deux `sha256`.
Ce qui va bien : `import` le dit une fois (`only_in_xml`), et `build/jeu.rbxlx` garde la ligne, mêmes octets.
Gravité : faible tant que Roblox n'ajoute pas un type ; la perte est alors muette à l'envoi.
La conclusion change si `build` ou `push` répète `only_in_xml`.
