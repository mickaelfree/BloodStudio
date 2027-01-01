# Un achat Robux refusé n'est jamais redemandé

Attendu : un jeu qui répond `NotProcessedYet` est rappelé avec le même `PurchaseId` quand le joueur revient, ou achète encore (règle de `ProcessReceipt` ; `kits/produits/code/server/Produits.blood:8` compte dessus).
Obtenu : « essai 1 », puis plus rien ; `manque.play` échoue. Témoin sain : `sain.play` passe.
Commande (ICI = ce dossier, T = un dossier vide) :
`build/studio import $ICI/jeu.rbxlx $T/r; mkdir $T/r/play; cp $ICI/*.play $T/r/play; build/studio play $T/r`
Cause : `studio/sim/existing_play.blood:705-720`, `buy` appelle une fois, avec un numéro neuf à chaque achat.
Conclusion limitée au simulateur. Elle change si `manque.play` passe, ou si une ligne de `.play` redonne un reçu.
