# Deux cas qui abaissent B17 et B48
- `minerai-par-ascenseur` : un plateau monte jusqu'au minerai. `build/studio robot` dit « grave · partie-impossible ». Attendu : 0 grave. Le simulateur ne porte pas le joueur : plateau à 24, joueur à 4.5. Que Roblox le porte est supposé, pas essayé.
- `impasse-trois-recoltes` : trois récoltes de 5 au plus, un outil à 75. Le robot dit « 0 grave ». Attendu : `bloque`, comme pour `docs/epreuve/lot0/impasse-minerai-unique`.
Commande : copier le dossier dans un dossier vide, puis `build/studio robot DOSSIER`.
