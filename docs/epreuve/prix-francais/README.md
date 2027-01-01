# `studio game` rate un jeu français dès qu'un article coûte 10 000 ou plus
Commande : `T=$(mktemp -d); build/studio game francais-25000.fiche $T/a` (neuf lignes).
Attendu : `"ok":true`, comme pour `anglais-25000.fiche` et `francais-2500.fiche`.
Obtenu : `"ok":false`, partie Boutique : `LampeFrontale.Buy = 25,000 (found 25 000)`.
Cause : `studio/game/plays.blood:63` (`price_shown`) écrit le prix à l'anglaise ; la partie dit `language Ana fr-fr`, et le kit écrit donc `25 000`. Le jeu est juste, la partie a tort.
Touche aussi : l'exemple que `build/studio game` affiche lui-même (Pioche en acier, 250000), les trois fiches que `studio plan` a écrites (Galerie_Tresor, Phare_Et_Luciole), et tout jeu français après `studio balance --write`, que `studio note` conseille.
Témoins : les deux autres fiches de ce dossier. Aucune fiche de tests/game n'a d'article à 10 000 : seule CandyFactory a de tels prix, sur des machines, et sa partie ne les lit pas.
Ce qui changerait la conclusion : les trois fiches rendent `"ok":true`.

L'exemple du studio lui-même : `build/studio game | sed '1,/^EXEMPLE$/d' > $T/x.fiche; build/studio game $T/x.fiche $T/m` rend `"ok":false`. Les trois essais du client MCP en Blood partent de cet exemple et échouent pour cela (`studio/mcp/client_tests.blood`).
