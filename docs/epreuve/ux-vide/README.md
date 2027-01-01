# studio ux tombe dans l'état vide dès qu'un jeu a un marchand

Attendu : un rapport, même avec des défauts.
Obtenu : `ux : Main:8900: invalid argument #3 to 'clamp' (max must be greater than or equal to min)`, et rien d'autre.
`--etats` entier tombe aussi : les cinq autres états et la partie normale sont perdus.

    build/studio game ICI/Marchand.fiche $T/j; build/studio ux $T/j --appareil petit --etat vide --json

Témoin : `ICI/Temoin.fiche`, sans la ligne `marchand` : ok true. Aussi vu sur tests/game/CampDesMines.fiche, petit et tele ; plein, erreur, coupe et double y passent.
Plus court : build/studio new $T/k; build/studio add $T/k sac; build/studio ux $T/k --appareil petit --etat vide --json. Le kit menu seul passe. Cause exacte non cherchée.
Conclusion changée si : un jeu avec `sac` passe l'état vide.
