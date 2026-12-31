# Épreuves des kits

`bash tests/studio_kits.sh` joue ces parties dans un jeu neuf et dans un jeu existant inventé.

- `common/` : ajouté à chaque épreuve. `FakeStore` remplace la sauvegarde de Roblox et peut tomber en panne, être lente ou montrer un autre serveur. `Judge` obéit à ce que dit un joueur : `say Zed fail 3`.
- `NOM/kits` : les kits à ajouter. `NOM/code` et `NOM/play` : les tricheurs et les parties.

Le premier joueur arrivé porte le numéro 1, le suivant le numéro 2.
