# Deux copies d'un jeu ne se distinguent pas
`T=$(mktemp -d); build/studio game tests/game/RoyaumeMine.fiche $T/a; cp -r $T/a $T/b; build/studio state $T/a; build/studio state $T/b`
Attendu (mission, ligne 139) : une identité de projet et de copie dans chaque réponse, gardée si le jeu change de nom, neuve si on le copie.
Obtenu : les deux réponses disent `"project":"RoyaumeMine","revision":"r420f6c728c85"`. Aucun champ ne donne le dossier, la copie, le mode (édition ou partie) ou la place. L'outil MCP `copy` fait pareil.
Changer la ligne `name` de `studio.game` change `project` : c'est un nom, pas une identité.
Effet : un changement lu dans `a` et envoyé par erreur à `b` avec `--at r420f6c728c85` est accepté.
Témoin sain : les objets, eux, ont une identité. `oufjr2qy2` reste le même après déplacement, annulation, réouverture, dans la CLI, MCP et la fenêtre.
Ce qui changerait la conclusion : un champ stable, différent entre `a` et `b`.
