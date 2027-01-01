# Jeu à sac : la vente est morte, le robot dit 0 défaut
Commande : `T=$(mktemp -d); build/studio game GouffreAmbre.fiche $T/j`, puis dans `$T/j/code/server/Sac.blood`, fonction `visit`, changer `if !sellers[object] ||` en `if true || !sellers[object] ||`, puis `build/studio robot $T/j`.
Attendu : `bloque` grave : plus aucun moyen de gagner un seul Ecu.
Obtenu : `0 grave, 0 moyen`, `ok:true`, le même rapport que le jeu sain.
Pourquoi : le robot casse des rochers et touche le marchand, mais jamais dans cet ordre avec un sac rempli ; il finit sa visite sans un Ecu, puis reçoit 10 000 000. Sur le jeu sain aussi, les cinq achats sont « hors de prix ».
`studio note` perd de la même façon 12 points « pas mesurés » (premier gain, sauvegarde) sur tout jeu à sac sain ; les parties écrites par `studio game`, elles, voient la faute (4 sur 8 échouent).
Témoin : `parcours-honnete/Honnete.play`, sans aucun `give`, gagne 120 Ecus en deux ventes.
Ce qui changerait la conclusion : un grave sur la copie cassée, et des achats payés par le robot sur la saine.
