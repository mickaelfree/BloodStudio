# L'argent effacé à chaque retour : 86 sur 100 et validé

Attendu : une sauvegarde perdue empêche la validation.
Obtenu : note 86 comme le jeu sain, robot 0 grave, `plan verifie` ok true.

    build/studio game ICI/Mini.fiche $T/j; cp ICI/code/server/Cadeau.blood $T/j/code/server/
    build/studio plan verifie $T/j; build/studio robot $T/j

Témoins : sauvegarde entière perdue (clef changée à chaque appel) : 62 et promesse cassée ; une partie qui quitte et revient (docs/epreuve/credit-double/play/Retour.play) trouve 0 au lieu de 100.
Conclusion changée si : le robot garde de l'argent, part, revient et compare.
