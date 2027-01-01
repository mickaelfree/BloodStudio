# Deux fenêtres sur un jeu : un seul Annuler défait le travail des deux
`T=$(mktemp -d); build/studio game tests/game/RoyaumeMine.fiche $T/a; build/bloodstudio-desk $T/a --gestes deplacer.gestes --image $T/1.png & build/bloodstudio-desk $T/a --gestes autre.gestes --image $T/2.png; wait; build/bloodstudio-desk $T/a --gestes annuler.gestes --image $T/3.png; sed -n 2,3p $T/a/maps/Carriere.place`
La première déplace un rocher de 3 studs, la seconde en déplace un autre de 1 stud, en même temps.
Attendu : Annuler rend le dernier geste ; l'autre reste.
Obtenu, 3 fois sur 3 : les deux rochers reviennent à leur départ, et la fenêtre dit « Annulé. ».
Cause : chaque fenêtre nomme son geste `desk-NOMBRE-1` (`--drag`, studio/desk/desk.blood:215) ; deux fenêtres ouvertes au même état prennent le même nom, et le journal réunit leurs gestes. Le champ `by` reste vide.
Témoin : les mêmes gestes l'un après l'autre donnent deux annulations.
Ce qui changerait la conclusion : un seul des deux rochers revient.
