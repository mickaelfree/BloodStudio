# La variante ne sait pas renommer le filon rare
Commande : `T=$(mktemp -d); build/studio game GouffreAmbre.fiche $T/g; build/studio variant $T/g EscadreBrume-avec-filon.variant $T/e`
Attendu : « Filon ambre > Epave doree » accepté (mission, ligne 63 : « le filon en épave »).
Obtenu : refusé, « Rien ne s'appelle « Filon ambre » dans le premier jeu ».
Sans cette ligne (`../fiches/EscadreBrume.variant`), le jeu se fait, `not_renamed` est vide, mais les joueurs lisent « Filon ambre est là ! » en pleine mer (`RecolteSettings.blood:28`).
Le « Vendre ici » du marchand ne se change pas non plus.
Témoin : les dix autres noms passent et les dix parties réussissent.
Ce qui changerait la conclusion : la ligne acceptée, ou « Filon ambre » dans `not_renamed`.
