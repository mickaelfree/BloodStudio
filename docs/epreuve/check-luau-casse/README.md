# `studio check` dit oui à un script Luau qui ne se lit pas

Attendu : `check` d'un jeu reçu refuse, avec `src/ServerScriptService/Main.server.luau` et la ligne 2, code 2.
Obtenu : `"ok":true … "issues":[]`, code 0, comme pour `sain.rbxlx`. `build` aussi. Seul `studio play` le dit.
Commande (ICI = ce dossier, T = un dossier vide) :
`build/studio import $ICI/casse.rbxlx $T/c; build/studio check $T/c; echo $?`
Témoin : `mkdir $T/c/play; echo 'join A' > $T/c/play/a.play; build/studio play $T/c` répond « Main:2: Expected identifier ».
`studio api check $T/c` met la faute dans `skipped`, avec `ok:true` et le code 0.
Un jeu neuf en Blood n'a pas ce défaut. La conclusion change si `check` rend 2 ici.
