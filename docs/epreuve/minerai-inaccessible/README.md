# `studio play` dit « réussi » quand aucun joueur ne peut atteindre le minerai
Trois jumeaux, la même partie (`touch Ana Ore`, 5 pièces). `sain` : minerai au sol. `faute-trop-haut` : 40 studs en l'air. `faute-cage` : quatre murs.
Commande : `T=$(mktemp -d); cp -r DOSSIER $T/j; build/studio play $T/j; build/studio robot $T/j`
Attendu : `play` réussit sur `sain`, rate ou avertit sur les deux autres.
Obtenu : `play` rend `"ok":true` et `stat Coins = 5 (found 5)` sur les trois, code 0.
Témoin : `studio robot` fait bien la différence (0 grave sur `sain`, `partie-impossible` grave sur les deux autres). La détection existe donc ; `play`, `game`, `check` et `change` ne la disent pas.
Même chose sur un jeu de fiche : déplacer le premier rocher de RoyaumeMine de 60 studs en hauteur laisse 6 parties sur 6 réussies et `state` sans problème.
Ce qui changerait la conclusion : un avertissement « jamais atteignable à pied » dans la réponse de `play`, ou un verbe de partie qui marche vraiment.
