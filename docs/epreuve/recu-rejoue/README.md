# Un reçu Roblox payé deux fois n'est vu par personne
`sain` note les `PurchaseId` déjà payés. `faute` ne le fait pas : le même reçu crédite deux fois.
Commande : `T=$(mktemp -d); cp -r DOSSIER $T/j; build/studio play $T/j; build/studio robot $T/j`
Attendu : `robot` accuse `faute`, et une partie peut renvoyer le même reçu (`buy Ana 501` deux fois avec le même numéro).
Obtenu : `robot` rend la même réponse sur les deux (0 grave). Chaque `buy` fabrique un reçu neuf (`"play-" .. receipts`, studio/sim/existing_play.blood:716 ; `"robot-" .. receipts`, studio/robot/probe.blood:746).
Témoin : `play/Recu.play` passe par un script ajouté au jeu qui rejoue le reçu « abc » : 100 sur `sain`, 200 sur `faute` (partie ratée). La faute est donc réelle.
`play/Achat.play`, seule écriture possible sans toucher au jeu, réussit sur les deux.
Ce qui changerait la conclusion : un mot de partie comme `receipt Ana 501 abc`, ou une ligne du robot « reçu rejoué ».
