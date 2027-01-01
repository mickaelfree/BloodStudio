# Le premier changement coupé : `undo` ne le reprend pas
Attendu : `studio state coupe` dit « the next change, undo or redo takes it back » ; donc `undo` rend la carte d'avant.
Obtenu : `NOTHING_TO_UNDO`, code 2 ; `maps/Arena.scene` garde `add Grass 1 0 0`, `.studio/pending.json` reste. `check`, `build` et `play` répondent ok sur la carte coupée, sans avis.
Commande : `cp -r DOSSIER/coupe $T/c; build/studio state $T/c; build/studio undo $T/c; diff $T/c/maps/Arena.scene DOSSIER/sain/maps/Arena.scene`
Témoin : sur `sain`, un `change … --write` non coupé puis `undo` rend la carte, octet pour octet. Sur `coupe`, un `change` (même refusé CONFLICT) répare bien.
`coupe` vient d'un vrai SIGKILL de `build/bloodstudio-ops change coupe move o2wypavul,o5fga2fqi,ob645tv3g 1 0 0 --at r6db6ebf798ee --write`.
Cause lue : `studio/ops/act.blood:475`, `turn` répond avant `recover` quand `.studio/state.json` n'existe pas encore, donc seulement au premier changement d'un jeu.
Ce qui ferait changer la conclusion : `undo` répond UNDONE ou répare, et le diff est vide.
