# Un son de plus change la vie des adversaires

Attendu : donner un numéro au son d'un tir ne change que le son.
Obtenu : `TirAdversaires/Biscuit Health : 70 → 100` à 4,917 s, et le tableau des scores.

    build/studio new $T/a; build/studio add $T/a tir; build/studio add $T/a sons; cp ICI/Tirs.play $T/a/play/
    cp -r $T/a $T/b; sed -i 's/armes_tir: \[\]/armes_tir: [1001]/' $T/b/code/shared/SonsSettings.blood
    build/studio replay $T/a Tirs --no-image --all --with $T/b

Cause montrée : sans les deux `math.random` de `code/client/Sons.blood` (lignes 120 et 153) dans les deux copies, plus aucune vie ne change. Dans le simulateur, un tirage du joueur avance donc ceux du serveur.
Témoin : deux joueurs sans adversaire (essais/Recul.play) : seuls les objets du son diffèrent.
Conclusion changée si : chaque côté a sa propre suite de tirages. Non vérifié dans Roblox.
