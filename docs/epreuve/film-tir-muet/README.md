# Un film où l'on tire est muet

Attendu : « Les pas, coups et pièces viennent seuls » (studio/film/README.md) ; deux coups de feu s'entendent à 2,0 et 4,5 s.
Obtenu : aucun échantillon du film ne dépasse 0. Le kit `sons` ajouté ne change rien.

    build/studio new $T/j; build/studio add $T/j tir; cp -r ICI/play ICI/films $T/j/
    build/studio film $T/j Tirs --rapide

Témoins : `Avec.film` (ligne `son armes_pistolet 2.0`) s'entend à 2,000 s ; un film d'une partie de récolte a ses coups tout seul.
Cause vue : `heard` dans studio/film/score.blood ne connaît que pas, saut, coup, casse, prise, clic, arme ; il n'écoute pas `Sons.play`.
Conclusion changée si : le film prend les sons demandés par les scripts du jeu.
