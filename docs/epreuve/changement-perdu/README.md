# Un déplacement fait pendant `studio theme` disparaît sans un mot
`T=$(mktemp -d); build/studio game tests/game/RoyaumeMine.fiche $T/a; (build/studio theme $T/a foret > $T/t) & sleep 0.6; build/studio change $T/a --at REVISION --write move oufjr2qy2 3 0 0; wait; grep -- "-8.9 0.5 -35.4" $T/a/maps/Carriere.place; cat $T/t` (REVISION : `build/studio state $T/a`)
Attendu : l'un des deux attend, ou est refusé, ou `theme` garde la carte changée.
Obtenu : `change` dit CHANGED ; `theme` dit ok, `"kept":[]` ; le rocher déplacé n'est plus dans la carte.
Ensuite `undo` refuse : « maps/Carriere.place was changed by another program since event 1 ».
Témoin : le même déplacement fait avant `theme` est gardé (`"kept":["maps/Carriere.place"]`).
Voisins sains : `game` pendant huit `change` : rien de perdu ; deux `add` ensemble : les deux kits sont là.
Cause probable : `theme` choisit quoi écrire au début, travaille deux secondes, puis écrit sans relire et sans le verrou de `change`.
Ce qui changerait la conclusion : le rocher à -8.9, ou un refus.
