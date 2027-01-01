# La page de `studio replay` passe parfois par-dessus le problème sans s'arrêter
Commande : `T=$(mktemp -d); build/studio game mine.fiche $T/j; cp Faux.play $T/j/play/; build/studio replay $T/j Faux`, puis ouvrir `$T/j/build/replay/Faux/Faux.html` et cliquer « Lire », « Pause au problème » allumé.
Attendu : arrêt à 10.5 s (le contrôle raté), à chaque fois.
Obtenu : d'habitude oui (18 lectures sur 18 puis 25 sur 25), mais 2 lectures sur 4 dans un premier essai ont fini à 12.0 s sans s'arrêter.
Cause : studio/replay/page.blood:141, `x.at>from+5e-4 && x.at<=to` : si une image tombe dans la demi-milliseconde avant le problème, celui-ci n'est ni dans ce pas ni dans le suivant.
Témoin à horloge fausse : une image à 10.4000 s ou 10.4990 s, arrêt à 10.5 ; une image à 10.4997 s, arrêt à 12.
Ce qui changerait la conclusion : arrêt à 10.5 avec une image à 10.4997 s.
