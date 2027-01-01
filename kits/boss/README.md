# Kit `boss`

Un bloc `Boss_Roi` dans la carte est la place de Roi. Il prévient : le sol montre la forme du coup, puis le coup tombe. Ses phases, ses coups et ses nombres sont dans `BossSettings`. Le corps, la vie et qui peut le frapper viennent du kit `ennemis`.

## Ce qu'un jeu ajoute, sans changer ce kit

Dans un script du jeu (`code/server/`), après `let Boss = require(game.GetService("ServerScriptService").Boss)`. La règle commune est dans [kits/README.md](../README.md#brancher-un-kit-sans-le-modifier).

| Pour… | Écrire |
| --- | --- |
| un son, une musique, une porte qui se ferme quand il s'éveille | `Boss.on_wake({ enemy, id => … })` |
| une annonce, des renforts à chaque phase | `Boss.on_phase({ enemy, id, phase => … })` |
| un effet quand le coup tombe | `Boss.on_blow({ enemy, id, name => … })`, `name` : une ligne de `Moves` |
| un poison, un ralentissement pour qui est touché | `Boss.on_hit({ player, enemy, id, name, answer => if answer == "hit" { … } })` |
| un objet donné à chacun de ceux qui l'ont battu | `Boss.on_win({ player, id, share, gained => … })` |
| une porte qui s'ouvre quand il tombe | `Boss.on_fall({ enemy, id, parts => … })` |
| un niveau ou un ticket pour le combattre | `Boss.add_rule({ player, enemy => return if player.GetAttribute("Level") == 10 { true } else { "Level 10 first" } })` |
| un double gain | `Boss.add_gain({ player, id => return 2 })` |
| un boss plus fort la nuit, ou à une place de la carte | `Boss.before_spawn({ plan => if plan.Block && plan.Block.GetAttribute("Hard") { plan.Life = 3; plan.Name = "Old King" } })` |
| un coup choisi selon le moment | `Boss.before_blow({ blow => if blow.Phase == 3 { blow.Move = "saut" } })` |
| un autre corps | `Body: "Dragon"`, le nom d'un modèle de `models/`, l'avant vers -Z. Il est mis à la taille `Size` et garde ses couleurs ; il se penche et saute d'une pièce, sans bouger les bras |
| un autre écran | `Screen: false`. Sur son modèle : `BossId`, `BossName`, `Phase`, `Phases`, `Stunned`, `Step`, et la vie de son `Humanoid`. Les formes au sol restent |

Un `Body` que personne ne connaît est dit au démarrage, et le boss prend l'aspect de Roi.

## Limites

- Les formes des coups sont cinq. Une autre : un coup avec `Damage: 0`, et `on_blow` qui fait le reste ; le sol montre alors la forme choisie, pas la sienne.
- `add_gain` ne change pas ce que paie le boss d'un autre kit (`vagues`) : c'est lui qui paie.
