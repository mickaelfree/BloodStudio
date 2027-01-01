# Un style coupé net : le jeu ne se construit plus, et refaire la commande dit « ok »
Préparer : `T=$(mktemp -d); build/studio game tests/game/RoyaumeMine.fiche $T/a; build/studio build $T/a` (une place qui se construit).
Couper pile pendant l'écriture : `strace -f -qq -e trace=renameat -e inject=renameat:signal=KILL:when=133 -o /dev/null build/studio theme $T/a foret`
Puis : `build/studio check $T/a; build/studio theme $T/a foret; build/studio check $T/a`
Attendu : la reprise finit le style ou rend l'ancien jeu, comme `studio game` et `studio change`.
Obtenu : check « models/Decor_Mare does not exist » ; la reprise répond `"ok":true`, code 0, avec `"kept":["maps/Carriere.place",…]` (elle croit que le propriétaire a changé les cartes) ; check échoue encore. Une troisième fois, `theme mine` et `studio game` ne réparent pas non plus.
Pareil pour `studio map $T/a`, coupé à 120 ; coupé à 114, la reprise est refusée, et le jeu reste cassé.
Cause : les fichiers sont écrits un par un, et `studio.made`, qui dit lesquels viennent du studio, presque en dernier. `studio game` l'écrit en premier : il se reprend bien.
Témoin : `studio game` coupé à 2, 3, 6, 8, 9 ou 10, puis relancé, donne le même jeu qu'un essai sans coupure.
Le numéro 133 dépend de la machine et du jeu : essayer de 126 à 145. Ce qui changerait la conclusion : check ok après la reprise.
