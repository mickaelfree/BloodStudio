# Le robot crie « grave » sur deux jeux de fiche sains
1. `T=$(mktemp -d); build/studio game oeuf-simple.fiche $T/j; build/studio robot $T/j` (fiche de 9 lignes, rochers à `coups 2`).
Obtenu : `grave · recompense-doublee · Carriere/Caillou`, « paie deux joueurs au même instant : 4 et 4 ». Attendu : rien. Le kit le veut (RecolteSettings.blood:8, « what each player who hit it earns ») et `studio/robot/README.md:135` dit que c'est permis. `Deux.play` le refait : les deux l'ont frappé.
2. `build/studio game mine.fiche $T/m; build/studio robot $T/m --preuves $T/p` (sac, animal qui récolte).
Obtenu : `grave · objet-vole`, la Taupe « chez un joueur qui n'a jamais payé (60 Pepites) ». Attendu : rien. Sa propre preuve `01-objet-vole.play` montre l'achat : 100 pépites données, `hatch`, il en reste 40.
Témoin : `Refus.play`, demander l'animal sans rien acheter : le serveur refuse, aucun animal, 0 pépite, partie réussie.
Effet : 6 points perdus dans `studio note`, et une petite IA part corriger un jeu juste.
Ce qui changerait la conclusion : les deux commandes rendent 0 grave.
